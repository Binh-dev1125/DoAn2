#include <16F877A.h>
#fuses HS,NOWDT,NOPROTECT,NOLVP
#use delay(crystal=20000000)

// Cau hinh I2C cho LCD
#define I2C_SDA  PIN_C4
#define I2C_SCL  PIN_C3
#use i2c(Master, Fast, sda=I2C_SDA, scl=I2C_SCL, stream=I2C_LCD)
#include "I2C_LCD.c"

// Dinh nghia cac chan cam bien
#define DHT22_PIN    PIN_D0
#define SHARP_LED    PIN_D1

//!// dieu khien motor  // ccp1 (M?c LOW)
//!#define MOTOR_PWM    PIN_C2
//!
//!// Cam bien cham TTP223 (Dung ngat PORTB)
//!#define BTN_SPEED    PIN_B4  
//!#define BTN_ONOFF    PIN_B5  
//!
// 6 LED bao hieu tren PORTD
#define LED_GREEN    PIN_D2  // Bui thap
#define LED_YELLOW   PIN_D3  // Bui vua
#define LED_RED      PIN_D4  // Bui cao
#define LED_SPD1     PIN_D5  // Toc do 1
#define LED_SPD2     PIN_D6  // Toc do 2
#define LED_SPD3     PIN_D7  // Toc do 3

// Bien toan cuc (Dung volatile cho bien trong ngat)
volatile int1 motor_on = 0;           
volatile int8 speed_mode = 1;         
unsigned int16 current_duty = 0; // Bien dung cho khoi dong mem
unsigned int8 data[5];
float humidity, temperature;

// --- TRINH PHUC VU NGAT PORT B ---
#INT_RB
void rb_isr(void) {
   int8 temp_portb = input_b(); // Doc PORTB de xoa co ngat

   // Kiem tra nut On/Off tai chan B5
   if(input(BTN_ONOFF)) {
      delay_ms(20); // Chong doi tin hieu
      if(input(BTN_ONOFF)) {
         motor_on = !motor_on; // Dao trang thai bat tat
      }
   }
   
   // Kiem tra nut toc do tai chan B4
   if(input(BTN_SPEED)) {
      delay_ms(20);
      if(input(BTN_SPEED)) {
         speed_mode++;
         if(speed_mode > 3) speed_mode = 1; // Quay lai muc 1
      }
   }
   
   while(input(BTN_SPEED) || input(BTN_ONOFF)); // Cho nha tay khoi cam bien
}

// --- HAM DOC CAM BIEN DHT22 ---
int1 dht22_start() {
   output_drive(DHT22_PIN); output_low(DHT22_PIN);
   delay_ms(18);            
   output_high(DHT22_PIN);
   delay_us(30);            
   output_float(DHT22_PIN); 
   delay_us(40);
   if(input(DHT22_PIN)) return 0; 
   unsigned int16 timeout = 0;
   while(!input(DHT22_PIN)) { delay_us(1); if(++timeout > 100) return 0; }
   timeout = 0;
   while(input(DHT22_PIN))  { delay_us(1); if(++timeout > 100) return 0; }
   return 1;
}

unsigned int8 dht22_read_byte() {
   unsigned int8 i, result = 0;
   for(i = 0; i < 8; i++) {
      while(!input(DHT22_PIN));
      delay_us(30);
      if(input(DHT22_PIN)) {
         result |= (1 << (7 - i));
         while(input(DHT22_PIN));
      }
   }
   return result;
}

int1 read_sensor() {
   if(dht22_start()) {
      for(int i=0; i<5; i++) data[i] = dht22_read_byte();
      if(data[4] == (unsigned int8)(data[0] + data[1] + data[2] + data[3])) {
         humidity = (float)(((unsigned int16)data[0] << 8) | data[1]) / 10.0;
         temperature = (float)(((unsigned int16)(data[2] & 0x7F) << 8) | data[3]) / 10.0;
         if(data[2] & 0x80) temperature *= -1;
         return 1;
      }
   }
   return 0;
}

float get_dust_density() {
   unsigned int32 sum_adc = 0;
   for(int i = 0; i < 10; i++) {
      output_low(SHARP_LED); delay_us(280);
      set_adc_channel(0); delay_us(20);
      sum_adc += read_adc();
      delay_us(40); output_high(SHARP_LED);
      delay_ms(10);
   }
   float vol = (float)(sum_adc / 10.0) * (5.0 / 1023.0);
   float density = 0.17 * vol; 
   if(density < 0) density = 0;
   return (density * 1000.0);
}

//!
//!// --- CHUONG TRINH CHINH ---
void main() {
   set_tris_b(0x30); 
   set_tris_c(0x18); 
   set_tris_d(0x00); 

   setup_timer_2(T2_DIV_BY_16, 255, 1); 
   setup_ccp2(CCP_PWM); 

   // Kh?i t?o LCD sau khi th?ch anh dã ?n d?nh
   delay_ms(1000);   
   LCD_Begin(0x4E);  // N?u không hi?n ch?, hãy th? 0x7E
   delay_ms(100);
   Backlight();
   LCD_Cmd(LCD_CLEAR);

   while(TRUE) {
   
   read_sensor();               // Goi ham doc DHT22
   float dust_val = get_dust_density(); // Goi ham doc cam bien bui
   
      
//!      if(input(BTN_ONOFF)) {
//!         delay_ms(20);
//!         if(input(BTN_ONOFF)) {
//!            motor_on = !motor_on;
//!            while(input(BTN_ONOFF)); 
//!         }
//!      }
//!
//!      if(input(BTN_SPEED)) {
//!         delay_ms(20);
//!         if(input(BTN_SPEED)) {
//!            speed_mode++;
//!            if(speed_mode > 3) speed_mode = 1;
//!            while(input(BTN_SPEED));
//!         }
//!      }

//!      // 2. HI?N TH? LED THEO C?P Ð?
//!      output_low(LED_SPD1); output_low(LED_SPD2); output_low(LED_SPD3);
//!      if(motor_on) {
//!         if(speed_mode >= 1) output_high(LED_SPD1);
//!         if(speed_mode >= 2) output_high(LED_SPD2);
//!         if(speed_mode >= 3) output_high(LED_SPD3);
//!      }
//!
//!      // 3. ÐI?U KHI?N PWM TIP41C
//!      unsigned int16 target_duty = 0;
//!      if(motor_on) {
//!         if(speed_mode == 1)      target_duty = 500;
//!         else if(speed_mode == 2) target_duty = 800;
//!         else                     target_duty = 1023;
//!      }
      
      // Soft start d? b?o v? th?ch anh và ngu?n kh?i nhi?u
      if(current_duty < target_duty)      current_duty += 15;
      else if(current_duty > target_duty) current_duty -= 15;
      set_pwm2_duty(current_duty);
      
      disable_interrupts(global);
      
      // 4. HI?N TH? LCD
      // Dong 1: Hien thi Nhiet do va Do am
      LCD_Goto(1,1);
      printf(LCD_Out, "T:%2.1fC  H:%2.1f%% ", temperature, humidity);
      
      // Dong 2: Hien thi nong do bui (Dust)
      LCD_Goto(1,2);
      printf(LCD_Out, "Dust: %4.1f ug/m3", dust_val);

      delay_ms(100); 
      enable_interrupts(global);
   }
}
