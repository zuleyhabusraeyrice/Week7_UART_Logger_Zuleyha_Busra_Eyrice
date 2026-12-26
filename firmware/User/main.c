#include "NuMicro.h"
#include "uart_logger.h"
#include <stdio.h>
#include <math.h>
#include "adxl345.h"

static volatile uint32_t milliseconds;
void SysTick_Handler(void)
{
    ++milliseconds;
}

static void Pot_Init(void)
{
    SYS_UnlockReg();

    CLK_EnableModuleClock(ADC_MODULE);
    CLK_SetModuleClock(ADC_MODULE, CLK_CLKSEL2_ADCSEL_PCLK1,
                       CLK_CLKDIV0_ADC(4));

    GPIO_SetMode(PB, BIT3, GPIO_MODE_INPUT);
    SYS->GPB_MFPL = (SYS->GPB_MFPL & ~SYS_GPB_MFPL_PB3MFP_Msk)
                  | SYS_GPB_MFPL_PB3MFP_ADC0_CH3;
    GPIO_DISABLE_DIGITAL_PATH(PB, BIT3);
    GPIO_SetMode(PB, BIT15, GPIO_MODE_INPUT);
    SYS->GPB_MFPH = (SYS->GPB_MFPH & ~SYS_GPB_MFPH_PB15MFP_Msk)
                  | SYS_GPB_MFPH_PB15MFP_ADC0_CH15;
    GPIO_DISABLE_DIGITAL_PATH(PB, BIT15);
    GPIO_SetMode(PB, BIT2, GPIO_MODE_INPUT);
    SYS->GPB_MFPL = (SYS->GPB_MFPL & ~SYS_GPB_MFPL_PB2MFP_Msk)
                  | SYS_GPB_MFPL_PB2MFP_ADC0_CH2;
    GPIO_DISABLE_DIGITAL_PATH(PB, BIT2);
    ADC_POWER_ON(ADC);
    ADC_Open(ADC, ADC_ADCR_DIFFEN_SINGLE_END,
             ADC_ADCR_ADMD_CONTINUOUS,BIT2 | BIT3 | BIT15);
    ADC_START_CONV(ADC);

    SYS_LockReg();
}

static void Ntc_FormatTemp(unsigned raw, char *text, size_t size)
{
    const float beta_k = 3435.0f;  // TSM 10 kΩ için varsayılan değer

    if (raw == 0U || raw >= 4095U) {
        snprintf(text, size, "ERR");
        return;
    }

    float r_ntc = 10200.0f * raw / (4095U - raw);
    float kelvin = 1.0f / (1.0f / 298.15f + logf(r_ntc / 10000.0f) / beta_k);
    float celsius = kelvin - 273.15f;

    int tenths = (int)lroundf(celsius * 10.0f);
    int magnitude = (tenths < 0) ? -tenths : tenths;
    snprintf(text, size, "%s%d.%d", tenths < 0 ? "-" : "",
             magnitude / 10, magnitude % 10);
}

static void Accel_FormatG(float g, char *text, size_t size)
{
    int hundredths = (int)lroundf(g * 100.0f);
    int magnitude = (hundredths < 0) ? -hundredths : hundredths;

    snprintf(text, size, "%s%d.%02d", hundredths < 0 ? "-" : "",
             magnitude / 100, magnitude % 100);
}

int main(void)
{
    const UART_Logger_t *logger = UART_Logger_GetInstance();
    uint32_t last = 0;
    logger->init();
    Pot_Init();

    ADXL345_Object_t *accel = ADXL345_GetInstance();
    uint8_t accel_id = 0U;

    if (accel->init(accel) == 1U) {
        accel_id = accel->read_devid(accel);
    }

    GPIO_SetMode(PC, BIT12, GPIO_MODE_INPUT);   // SW2 butonunu oku
    GPIO_SetMode(PF, BIT8, GPIO_MODE_OUTPUT);  // LED5'i kontrol et
    SystemCoreClockUpdate();
    if (SysTick_Config(SystemCoreClock / 1000u) != 0u)
        for (;;) { __WFI(); }
    for (;;) {
        uint32_t now = milliseconds;
        if ((uint32_t)(now - last) >= 1000u) {
            last = now;
            uint32_t raw = ADC_GET_CONVERSION_DATA(ADC, 3);
            unsigned pot = (unsigned)((raw * 100U + 2047U) / 4095U);
            uint32_t ldr_raw = ADC_GET_CONVERSION_DATA(ADC, 15);
            unsigned light = 100U - (unsigned)((ldr_raw * 100U + 2047U) / 4095U);
            unsigned button = (PC12 == 0U) ? 0U : 1U;

            unsigned ntc_raw = (unsigned)ADC_GET_CONVERSION_DATA(ADC, 2);

            char temp_text[12];
            Ntc_FormatTemp(ntc_raw, temp_text, sizeof(temp_text));

            ADXL345_Data_t sample;
            char ax[12] = "ERR";
            char ay[12] = "ERR";
            char az[12] = "ERR";

            if (accel_id == 0xE5U && accel->read_xyz(accel, &sample) == 1U) {
                Accel_FormatG(sample.g_x, ax, sizeof(ax));
                Accel_FormatG(sample.g_y, ay, sizeof(ay));
                Accel_FormatG(sample.g_z, az, sizeof(az));
            }

            char line[96];
            snprintf(line, sizeof(line),
                     "$LOG,TEMP:%s,LDR:%u,POT:%u,AX:%s,AY:%s,AZ:%s,BTN:%u\r\n",
                     temp_text, light, pot, ax, ay, az, button);


            if (logger->write_line(line))
            {
                PF8 ^= 1U;
            }
            static uint32_t olcum_sayisi = 0U;
            olcum_sayisi++;

            if (olcum_sayisi == 10U) {
                olcum_sayisi = 0U;

                char durum[64];
                snprintf(durum, sizeof(durum),
                         "$STAT,TX_OVF:%lu,RX_OVF:%lu\r\n",
                         (unsigned long)logger->get_tx_overflow_count(),
                         (unsigned long)logger->get_rx_overflow_count());

                logger->write_line(durum);
            }

        }
        __WFI();
    }
}
