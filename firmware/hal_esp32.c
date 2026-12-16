/*
 * HAL for ESP32 (ESP-IDF).
 *
 * The simulated board has no CAN transceiver, so the bus is replaced by two
 * queues: sent frames go to the log, and the button acts as a service tester
 * that sends the "clear trouble codes" frame.
 */
#include "hal_esp32.h"

#include "driver/gpio.h"
#include "driver/ledc.h"
#include "driver/uart.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_attr.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

#define SENSOR_CHANNEL ADC_CHANNEL_6 /* GPIO34 */
#define FAN_GPIO       GPIO_NUM_18
#define TESTER_GPIO    GPIO_NUM_4

#define ADC_MAX        4095u /* 12 bits */
#define ADC_FULL_MV    3300u

#define FAN_PWM_HZ     25000u /* above hearing range, typical for PC and car fans */
#define FAN_PWM_FULL   1024u  /* 10 bits */

#define CONSOLE_UART   UART_NUM_0
#define CONSOLE_BAUD   115200
#define UART_RX_BUFFER 256

#define CAN_QUEUE_SIZE 8u

static adc_oneshot_unit_handle_t adc;
static QueueHandle_t can_tx;
static QueueHandle_t can_rx;

/* Interrupt: only puts a frame in the queue, the control task handles it. */
static void IRAM_ATTR on_tester_button(void *arg)
{
    const hal_can_frame_t clear_dtc = {.id = 0x201u, .len = 1u, .data = {0x01u}};
    BaseType_t task_woken = pdFALSE;

    (void)arg;
    /* If the queue is full, the frame is lost, as on a real bus. */
    (void)xQueueSendFromISR(can_rx, &clear_dtc, &task_woken);
    portYIELD_FROM_ISR(task_woken);
}

static void init_sensor(void)
{
    const adc_oneshot_unit_init_cfg_t unit = {.unit_id = ADC_UNIT_1};
    const adc_oneshot_chan_cfg_t channel = {
        .atten = ADC_ATTEN_DB_12, /* widest input range */
        .bitwidth = ADC_BITWIDTH_12,
    };

    ESP_ERROR_CHECK(adc_oneshot_new_unit(&unit, &adc));
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc, SENSOR_CHANNEL, &channel));
}

static void init_fan(void)
{
    const ledc_timer_config_t timer = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = LEDC_TIMER_10_BIT,
        .timer_num = LEDC_TIMER_0,
        .freq_hz = FAN_PWM_HZ,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    const ledc_channel_config_t channel = {
        .gpio_num = FAN_GPIO,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = LEDC_CHANNEL_0,
        .timer_sel = LEDC_TIMER_0,
        .duty = FAN_PWM_FULL, /* fail-safe until the logic decides */
    };

    ESP_ERROR_CHECK(ledc_timer_config(&timer));
    ESP_ERROR_CHECK(ledc_channel_config(&channel));
}

static void init_tester_button(void)
{
    const gpio_config_t button = {
        .pin_bit_mask = 1ULL << TESTER_GPIO,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE, /* pressed = 0 */
        .intr_type = GPIO_INTR_NEGEDGE,
    };

    /* No debouncing: clearing the codes twice does no harm. */
    ESP_ERROR_CHECK(gpio_config(&button));
    ESP_ERROR_CHECK(gpio_install_isr_service(0));
    ESP_ERROR_CHECK(gpio_isr_handler_add(TESTER_GPIO, on_tester_button, NULL));
}

static void init_console(void)
{
    const uart_config_t uart = {
        .baud_rate = CONSOLE_BAUD,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
    };

    ESP_ERROR_CHECK(uart_driver_install(CONSOLE_UART, UART_RX_BUFFER, 0, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_param_config(CONSOLE_UART, &uart));
}

void hal_esp32_init(void)
{
    can_tx = xQueueCreate(CAN_QUEUE_SIZE, sizeof(hal_can_frame_t));
    can_rx = xQueueCreate(CAN_QUEUE_SIZE, sizeof(hal_can_frame_t));
    configASSERT((can_tx != NULL) && (can_rx != NULL));

    init_fan(); /* first, so the engine is cooled as soon as possible */
    init_sensor();
    init_console();
    init_tester_button();
}

uint32_t hal_time_ms(void)
{
    return (uint32_t)(esp_timer_get_time() / 1000); /* us to ms */
}

uint16_t hal_sensor_read_mv(void)
{
    int raw = 0;

    if (adc_oneshot_read(adc, SENSOR_CHANNEL, &raw) != ESP_OK) {
        return 0u; /* looks like a short circuit, which leads to the fail-safe state */
    }
    /* Good enough for the simulator. A real ESP32 needs ADC calibration. */
    return (uint16_t)(((uint32_t)raw * ADC_FULL_MV) / ADC_MAX);
}

void hal_fan_set_duty(uint8_t percent)
{
    ESP_ERROR_CHECK(ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0,
                                  (percent * FAN_PWM_FULL) / 100u));
    ESP_ERROR_CHECK(ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0));
}

bool hal_can_send(const hal_can_frame_t *frame)
{
    return xQueueSend(can_tx, frame, 0) == pdPASS; /* 0: never wait in the control loop */
}

bool hal_can_receive(hal_can_frame_t *frame)
{
    return xQueueReceive(can_rx, frame, 0) == pdPASS;
}

char hal_esp32_read_char(void)
{
    char received = '\0';

    while (uart_read_bytes(CONSOLE_UART, &received, 1, portMAX_DELAY) != 1) {
        /* try again */
    }
    return received;
}

hal_can_frame_t hal_esp32_next_sent_frame(void)
{
    hal_can_frame_t frame = {0};

    while (xQueueReceive(can_tx, &frame, portMAX_DELAY) != pdPASS) {
        /* try again */
    }
    return frame;
}
