/*
 * @Description: 屏幕测试：边框测试、字体测试、屏幕色泽测试，开机初始化后每3秒循环切换。
 * @Author: LILYGO_L
 * @Date: 2026-12-07
 * @LastEditTime: 2026-12-07
 * @License: GPL 3.0
 */
#include <Arduino.h>
#include "Arduino_DriveBus_Library.h"
#include "T-Keyboard-S3-Pro_Drive.h"
#include "Arduino_GFX_Library.h"
#include "pin_config.h"

#define IIC_MAIN_DEVICE_ADDRESS 0x01 // 主设备的IIC地址，默认为0x01
#define IIC_LCD_CS_DEVICE_DELAY 20   // 选定屏幕等待时间
#define SCREEN_TEST_INTERVAL 3000    // 测试切换间隔 (ms)

std::vector<unsigned char> IIC_Device_ID_Scan;
std::vector<unsigned char> IIC_Device_ID_Registry;

bool IIC_Device_ID_State = false;
uint8_t IIC_Master_Receive_Data = 0;

size_t IIC_Bus_CycleTime = 0;

Arduino_DataBus *bus = new Arduino_HWSPI(
    LCD_DC /* DC */, -1 /* CS */, LCD_SCLK /* SCK */, LCD_MOSI /* MOSI */, -1 /* MISO */);

Arduino_GFX *gfx = new T_KEYBOARD_S3_PRO_LCD_CLASS(
    bus, -1 /* RST */, 0 /* rotation */, T_KEYBOARD_S3_PRO_LCD_IPS /* IPS */,
    LCD_WIDTH /* width */, LCD_HEIGHT /* height */,
    T_KEYBOARD_S3_PRO_LCD_COL_OFFSET_1 /* col offset 1 */, T_KEYBOARD_S3_PRO_LCD_ROW_OFFSET_1 /* row offset 1 */,
    T_KEYBOARD_S3_PRO_LCD_COL_OFFSET_2 /* col offset 2 */, T_KEYBOARD_S3_PRO_LCD_ROW_OFFSET_2 /* row offset 2 */);

std::shared_ptr<Arduino_IIC_DriveBus> IIC_Bus =
    std::make_shared<Arduino_HWIIC>(IIC_SDA, IIC_SCL, &Wire);

void Select_Screen_All(std::vector<unsigned char> device_id, bool select)
{
    if (select == true)
    {
        for (int i = 0; i < device_id.size(); i++)
        {
            IIC_Bus->IIC_WriteC8D8(device_id[i],
                                   T_KEYBOARD_S3_PRO_WR_LCD_CS, 0B00011111); // 选定全部屏幕
            delay(IIC_LCD_CS_DEVICE_DELAY);
        }
    }
    else
    {
        for (int i = 0; i < device_id.size(); i++)
        {
            IIC_Bus->IIC_WriteC8D8(device_id[i],
                                   T_KEYBOARD_S3_PRO_WR_LCD_CS, 0B00000000); // 取消选定屏幕
            delay(IIC_LCD_CS_DEVICE_DELAY);
        }
    }
}

void LCD_Initialization(std::vector<unsigned char> device_id)
{
    Select_Screen_All(device_id, true);

    gfx->begin(4500000);
    gfx->fillScreen(BLACK);
    delay(500);

    Select_Screen_All(device_id, false);
}

void Screen_Border_Test(std::vector<unsigned char> device_id)
{
    Select_Screen_All(device_id, true);

    const int16_t screen_width = gfx->width();
    const int16_t screen_height = gfx->height();

    gfx->fillScreen(WHITE);
    gfx->drawRect(0, 0, screen_width, screen_height, RED);
    gfx->drawRect(4, 4, screen_width - 8, screen_height - 8, GREEN);
    gfx->drawRect(8, 8, screen_width - 16, screen_height - 16, BLUE);
    gfx->drawLine(0, 0, screen_width - 1, screen_height - 1, BLACK);
    gfx->drawLine(screen_width - 1, 0, 0, screen_height - 1, BLACK);

    Select_Screen_All(device_id, false);
}

void Screen_Font_Test(std::vector<unsigned char> device_id)
{
    Select_Screen_All(device_id, true);

    gfx->fillScreen(BLACK);
    gfx->setTextSize(1);
    gfx->setTextColor(WHITE);
    gfx->setCursor(4, 4);
    gfx->print("FONT TEST 1x/2x/3x");

    gfx->setTextSize(2);
    gfx->setTextColor(YELLOW);
    gfx->setCursor(4, 18);
    gfx->print("AbCd 0123");

    gfx->setTextSize(3);
    gfx->setTextColor(CYAN);
    gfx->setCursor(4, 40);
    gfx->print("Aa09!?");

    gfx->setTextSize(1);
    gfx->setTextColor(GREEN);
    gfx->setCursor(4, 70);
    gfx->print("ABCDEFGHIJKLM");
    gfx->setCursor(4, 80);
    gfx->print("nopqrstuvwxyz");

    gfx->setTextColor(MAGENTA);
    gfx->setCursor(4, 90);
    gfx->print("0123456789 +-*/=.");
    gfx->setTextColor(ORANGE);
    gfx->setCursor(4, 100);
    gfx->print("!@#$%&()[]{}<>?:;");

    gfx->setTextColor(WHITE);
    gfx->setCursor(4, 114);
    gfx->printf("%dx%d RGB565", gfx->width(), gfx->height());

    Select_Screen_All(device_id, false);
}

void Screen_Color_Test(std::vector<unsigned char> device_id, uint16_t color)
{
    Select_Screen_All(device_id, true);
    gfx->fillScreen(color);
    Select_Screen_All(device_id, false);
}

void Task1(void *pvParameters)
{
    while (1)
    {
        if (millis() > IIC_Bus_CycleTime)
        {
            if (IIC_Bus->IIC_Device_7Bit_Scan(&IIC_Device_ID_Scan) == true)
            {
                if (IIC_Device_ID_Scan.size() != IIC_Device_ID_Registry.size())
                {
                    IIC_Device_ID_State = true;
                }
            }

            IIC_Bus_CycleTime = millis() + 10;
        }
    }
}

void setup()
{
    Serial.begin(115200);
    Serial.println("Screen test: border -> font -> color (3000 ms each)");

    pinMode(KNOB_DATA_A, INPUT_PULLUP);
    pinMode(KNOB_DATA_B, INPUT_PULLUP);

    pinMode(LCD_RST, OUTPUT);
    digitalWrite(LCD_RST, HIGH);
    delay(100);
    digitalWrite(LCD_RST, LOW);
    delay(100);
    digitalWrite(LCD_RST, HIGH);
    delay(100);

    ledcAttachPin(LCD_BL, 1);
    ledcSetup(1, 2000, 8);
    ledcWrite(1, 0); // brightness 0 - 255

    while (IIC_Bus->begin(1000000UL) == false)
    {
        Serial.println("IIC_Bus initialization fail");
        delay(2000);
    }
    Serial.println("IIC_Bus initialization successfully");

    xTaskCreatePinnedToCore(Task1, "Task1", 10000, NULL, 1, NULL, 1);
    delay(1000);

    while (1)
    {
        bool temp = false;

        if (IIC_Device_ID_State == true)
        {
            delay(100);

            Serial.printf("Find IIC ID: %#X\n", IIC_Device_ID_Scan[0]);

            if (IIC_Device_ID_Scan[0] == IIC_MAIN_DEVICE_ADDRESS)
            {
                IIC_Device_ID_Registry.push_back(IIC_Device_ID_Scan[0]);

                std::vector<unsigned char> vector_temp;
                vector_temp.push_back(IIC_MAIN_DEVICE_ADDRESS);

                LCD_Initialization(vector_temp);

                temp = true;
            }
        }
        else
        {
            temp = false;
        }

        if (temp == true)
        {
            Serial.println("IIC_Bus select LCD_CS successful");
            break;
        }
        else
        {
            Serial.println("IIC ID not found");
            delay(1000);
        }
    }

    if (IIC_Bus->IIC_ReadC8_Delay_Data(IIC_MAIN_DEVICE_ADDRESS, T_KEYBOARD_S3_PRO_RD_DRIVE_FIRMWARE_VERSION, 20,
                                       &IIC_Master_Receive_Data, 1) == true)
    {
        Serial.printf("STM32 drive firmware version: %#X \n", IIC_Master_Receive_Data);
    }

    delay(100);
}

void loop()
{
    static uint8_t next_test = 0;
    static uint32_t test_started = 0;
    static bool test_displayed = false;

    if (IIC_Device_ID_State == true)
    {
        delay(1000);
        if (IIC_Device_ID_Scan.size() > IIC_Device_ID_Registry.size())
        {
            std::vector<unsigned char> new_devices;
            for (int i = IIC_Device_ID_Registry.size(); i < IIC_Device_ID_Scan.size(); i++)
            {
                new_devices.push_back(IIC_Device_ID_Scan[i]);
            }
            delay(1000);
            LCD_Initialization(new_devices);
        }
        IIC_Device_ID_Registry = IIC_Device_ID_Scan;
        IIC_Device_ID_State = false;
    }

    const uint32_t now = millis();
    if (test_displayed && now - test_started < SCREEN_TEST_INTERVAL)
    {
        delay(1);
        return;
    }

    switch (next_test)
    {
    case 0:
        Serial.println("Running: Border Test");
        Screen_Border_Test(IIC_Device_ID_Registry);
        break;
    case 1:
        Serial.println("Running: Font Test");
        Screen_Font_Test(IIC_Device_ID_Registry);
        break;
    case 2:
        Serial.println("Running: Color Test (RED)");
        Screen_Color_Test(IIC_Device_ID_Registry, RED);
        break;
    case 3:
        Serial.println("Running: Color Test (GREEN)");
        Screen_Color_Test(IIC_Device_ID_Registry, GREEN);
        break;
    case 4:
        Serial.println("Running: Color Test (BLUE)");
        Screen_Color_Test(IIC_Device_ID_Registry, BLUE);
        break;
    case 5:
        Serial.println("Running: Color Test (WHITE)");
        Screen_Color_Test(IIC_Device_ID_Registry, WHITE);
        break;
    case 6:
        Serial.println("Running: Color Test (BLACK)");
        Screen_Color_Test(IIC_Device_ID_Registry, BLACK);
        break;
    }

    test_started = now;
    test_displayed = true;
    next_test = (next_test + 1) % 7;
}
