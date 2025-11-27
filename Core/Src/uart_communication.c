#include "uart_communication.h"
#include "command_parser.h"
#include <stdio.h>
#include <string.h>

extern ADC_HandleTypeDef hadc1;
extern UART_HandleTypeDef huart2;

// Định nghĩa các trạng thái
typedef enum {
    IDLE,       // Chờ lệnh !RST#
    SEND_ADC,   // Đọc ADC và gửi dữ liệu
    WAIT_OK     // Chờ !OK# hoặc timeout
} CommState;

// Biến trạng thái
CommState comm_state = IDLE;
uint32_t timeout_counter = 0;      // Thời điểm bắt đầu đếm
uint32_t last_adc_value = 0;       // Lưu giá trị ADC để gửi lại khi timeout

void uart_communication_fsm(void) {
    switch(comm_state) {
        case IDLE:
            // Chờ lệnh RST
            if(command_flag == CMD_RST) {
                command_flag = 0;         // Xóa flag
                comm_state = SEND_ADC;    // Chuyển sang đọc và gửi ADC
            }
            break;

        case SEND_ADC:
            // Đọc giá trị ADC
            HAL_ADC_Start(&hadc1);
            HAL_ADC_PollForConversion(&hadc1, 100);
            last_adc_value = HAL_ADC_GetValue(&hadc1);  // Lưu lại
            HAL_ADC_Stop(&hadc1);

            // Tạo message theo format !ADC=xxxx#
            uint8_t msg[50];
            sprintf((char*)msg, "!ADC=%lu#\r\n", last_adc_value);

            // Gửi qua UART
            HAL_UART_Transmit(&huart2, msg, strlen((char*)msg), 1000);

            // Bắt đầu đếm timeout
            timeout_counter = HAL_GetTick();  // Lấy thời điểm hiện tại (ms)

            // Chuyển sang chờ OK
            comm_state = WAIT_OK;
            break;

        case WAIT_OK:
            // Kiểm tra có nhận !OK# không
            if(command_flag == CMD_OK) {
                command_flag = 0;         // Xóa flag
                comm_state = IDLE;        // Quay về chờ lệnh mới
            }
            // Kiểm tra timeout
            else if(HAL_GetTick() - timeout_counter > 3000) {  // 3000ms = 3s
                // Timeout! Gửi lại packet
                uint8_t msg[50];
                sprintf((char*)msg, "!ADC=%lu#\r\n", last_adc_value);  // Dùng giá trị cũ
                HAL_UART_Transmit(&huart2, msg, strlen((char*)msg), 1000);

                // Reset timeout để đếm lại 3 giây
                timeout_counter = HAL_GetTick();

                // VẪN Ở WAIT_OK (không chuyển trạng thái)
            }
            break;

        default:
            comm_state = IDLE;
            break;
    }
}
