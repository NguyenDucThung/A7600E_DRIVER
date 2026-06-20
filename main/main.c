#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

// INCLUDE DRIVER CỦA BẠN VÀO ĐÂY
#include "sim_a7600e.h"

static const char *TAG = "MAIN_APP";

void app_main(void) 
{
    // 1. Khởi động và cấu hình SIM ban đầu (Chỉ làm 1 lần duy nhất)
    sim_a7600e_power_on();
    sim_a7600e_init();
    vTaskDelay(pdMS_TO_TICKS(3000)); 
    
    sim_send_cmd("AT", "OK", 1000);
    sim_send_cmd("ATE0", "OK", 1000);
    sim_send_cmd("AT+CPIN?", "+CPIN: READY", 2000);
    sim_send_cmd("AT+CSQ", "OK", 1000);

    // Cấu hình APN Viettel 
    sim_send_cmd("AT+CGDCONT=1,\"IP\",\"v-internet\"", "OK", 2000);

    // Mở cổng mạng Internet sẵn luôn
    ESP_LOGI(TAG, "Dang mo cong mang Internet...");
    sim_send_cmd("AT+NETOPEN", "OK", 3000);
    vTaskDelay(pdMS_TO_TICKS(3000)); // Cho 3 giây để nhận IP từ nhà mạng
    
    ESP_LOGI(TAG, "--- Vao vong lap ban data lien tuc ---");

    while (1) 
{
    // 1. Thoát chế độ máy bay
    sim_set_airplane_mode(false);
    
    // 2. BẮT BUỘC: Chờ 8 giây để module quét và bám sóng Viettel ổn định
    ESP_LOGI(TAG, "Cho module SIM bam song nha mang...");
    vTaskDelay(pdMS_TO_TICKS(8000)); 
    
    // Kiểm tra thử xem sóng sánh ổn chưa trước khi vào việc
    sim_send_cmd("AT+CSQ", "OK", 1000);
    sim_send_cmd("AT+CEREG?", "OK", 1000); 

    // 3. Bây giờ sóng đã có, tiến hành mở cổng mạng để làm việc
    if (sim_send_cmd("AT+NETOPEN", "OK", 3000) == ESP_OK) {
        vTaskDelay(pdMS_TO_TICKS(2000)); // Đợi tí cho ổn định IP

        // Thực hiện gửi chuỗi dữ liệu JSON lên Firebase...
        // sim_send_to_firebase(json_buffer);
        
        // Gửi xong xuôi thì đóng cổng mạng lại
        sim_send_cmd("AT+NETCLOSE", "OK", 2000);
    }

    // 4. Công việc xong, lập tức cho SIM vào chế độ máy bay để tiết kiệm pin
    sim_set_airplane_mode(true);

    // 5. Cho ESP32 nghỉ ngơi chu kỳ dài (Ví dụ: 5 phút = 300.000 ms)
    ESP_LOGI(TAG, "Vao che do ngu dong, hoan thanh 1 chu ky.");
    vTaskDelay(pdMS_TO_TICKS(5000)); 
}
}