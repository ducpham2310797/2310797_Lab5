#include "command_parser.h"
#include <string.h>

// ✅ THÊM CÁC DÒNG NÀY
extern UART_HandleTypeDef huart2;
extern uint8_t buffer[30];
extern uint8_t index_buffer;

uint8_t command_flag = 0;
uint8_t command_data[30];

typedef enum {
    WAIT_START,     // Chờ ký tự '!'
    RECEIVE_DATA    // Nhận dữ liệu giữa ! và #
} ParserState;

ParserState parser_state = WAIT_START;
uint8_t cmd_index = 0;

void command_parser_fsm(void) {
    // Duyệt qua tất cả ký tự trong buffer
    for(int i = 0; i < index_buffer; i++) {
        uint8_t c = buffer[i];

        switch(parser_state) {
            case WAIT_START:
                if(c == '!') {
                    parser_state = RECEIVE_DATA;
                    cmd_index = 0;
                }
                break;

            case RECEIVE_DATA:
                if(c == '#') {
                    // Kết thúc chuỗi
                    command_data[cmd_index] = '\0';

                    // Phân tích lệnh
                    if(strcmp((char*)command_data, "RST") == 0) {
                        command_flag = CMD_RST;
                    }
                    else if(strcmp((char*)command_data, "OK") == 0) {
                        command_flag = CMD_OK;
                    }

                    // Quay về chờ lệnh tiếp
                    parser_state = WAIT_START;
                }
                else {
                    // Lưu ký tự vào command_data
                    command_data[cmd_index++] = c;

                    // Tràn buffer
                    if(cmd_index >= 30) {
                        cmd_index = 0;
                        parser_state = WAIT_START;
                    }
                }
                break;
        }
    }

    index_buffer = 0;  // Reset buffer
}
