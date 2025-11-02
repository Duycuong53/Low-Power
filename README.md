# FreeRTOS – Bài tập nâng cao: Event Groups, Sleep Mode và Standby (STM32F103)

##  Giới thiệu

Tài liệu này bao gồm ba bài thực hành nâng cao với **FreeRTOS và STM32**, tập trung vào các kỹ thuật đồng bộ và tối ưu năng lượng:
- Sử dụng **Event Groups** để điều phối đa tác vụ.  
- So sánh tiêu thụ năng lượng giữa chế độ **Delay** và **Sleep**.  
- Thực hiện **chế độ Standby** và đo năng lượng tiêu thụ của hệ thống.

---

##  Bài 1 – Đồng bộ Task bằng Event Groups

###  Yêu cầu
- Viết chương trình sử dụng cơ chế **Event Groups** trong FreeRTOS.  
- Có **1 Task chính (Controller Task)** điều phối **3 Task phụ (Worker Tasks)**.  
- Task chính sẽ:
  - Kích hoạt các task con hoạt động theo **thứ tự (sequential)** hoặc **đồng thời (parallel)**.  
  - Sử dụng các bit trong Event Group để ra tín hiệu điều khiển.  

###  Mục tiêu học tập
- Hiểu rõ cơ chế **Event Groups** trong FreeRTOS để đồng bộ hóa nhiều task cùng lúc.  
- Biết cách sử dụng:
  - `xEventGroupSetBits()`
  - `xEventGroupWaitBits()`
  - `xEventGroupClearBits()`  
- Ứng dụng cơ chế này để điều phối tiến trình phức tạp.

---

##  Bài 2 – So sánh chế độ Delay và Sleep

###  Yêu cầu
- Viết **2 chương trình STM32** có cùng chức năng (ví dụ: Blink LED, đo cảm biến).  
  1. **Chương trình 1:** sử dụng **vTaskDelay()** để tạo khoảng chờ.  
  2. **Chương trình 2:** sử dụng **chế độ Sleep** (chờ ngắt hoặc tick timer).  
- Dùng **đồng hồ đo dòng (amperemeter)** để so sánh **mức tiêu thụ điện năng** của hai chế độ.


