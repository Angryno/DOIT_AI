#include <stdlib.h>
#include <sys/cdefs.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_lcd_panel_interface.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_commands.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_check.h"
#include "esp_lcd_jd9853.h"

static const char *TAG = "JD9853";

typedef struct {
    int cmd;
    const void *data;
    size_t data_bytes;
    unsigned int delay_ms;
} jd9853_lcd_init_cmd_t;

typedef struct {
    esp_lcd_panel_t base;
    esp_lcd_panel_io_handle_t io;
    int reset_gpio_num;
    bool reset_level;
    int x_gap;
    int y_gap;
    uint8_t fb_bits_per_pixel;
    uint8_t madctl_val;
    uint8_t colmod_val;
} jd9853_panel_t;

static const jd9853_lcd_init_cmd_t vendor_specific_init_default[] = {
    {0xDF, (uint8_t[]){0x98, 0x53}, 2, 0},
    {0xDE, (uint8_t[]){0x00}, 1, 0},
    {0xB2, (uint8_t[]){0x23}, 1, 0},
    {0xB7, (uint8_t[]){0x00, 0x47, 0x00, 0x6F}, 4, 0},
    {0xBB, (uint8_t[]){0x1C, 0x1A, 0x55, 0x73, 0x63, 0xF0}, 6, 0},
    {0xC0, (uint8_t[]){0x44, 0xA4}, 2, 0},
    {0xC1, (uint8_t[]){0x16}, 1, 0},
    {0xC3, (uint8_t[]){0x7D, 0x07, 0x14, 0x06, 0xCF, 0x71, 0x72, 0x77}, 8, 0},
    {0xC4, (uint8_t[]){0x00, 0x00, 0xA0, 0x79, 0x0B, 0x0A, 0x16, 0x79, 0x0B, 0x0A, 0x16, 0x82}, 12, 0},
    {0xC8, (uint8_t[]){0x3F, 0x32, 0x29, 0x29, 0x27, 0x2B, 0x27, 0x28, 0x28, 0x26, 0x25, 0x17, 0x12, 0x0D, 0x04, 0x00, 0x3F, 0x32, 0x29, 0x29, 0x27, 0x2B, 0x27, 0x28, 0x28, 0x26, 0x25, 0x17, 0x12, 0x0D, 0x04, 0x00}, 32, 0},
    {0xD0, (uint8_t[]){0x04, 0x06, 0x6B, 0x0F, 0x00}, 5, 0},
    {0xD7, (uint8_t[]){0x00, 0x30}, 2, 0},
    {0xE6, (uint8_t[]){0x14}, 1, 0},
    {0xDE, (uint8_t[]){0x01}, 1, 0},
    {0xB7, (uint8_t[]){0x03, 0x13, 0xEF, 0x35, 0x35}, 5, 0},
    {0xC1, (uint8_t[]){0x14, 0x15, 0xC0}, 3, 0},
    {0xC2, (uint8_t[]){0x06, 0x3A, 0xE7}, 3, 0},
    {0xC4, (uint8_t[]){0x72, 0x12}, 2, 0},
    {0xBE, (uint8_t[]){0x00}, 1, 0},
    {0xDE, (uint8_t[]){0x02}, 1, 0},
    {0xE5, (uint8_t[]){0x00, 0x02, 0x00}, 3, 0},
    {0xE5, (uint8_t[]){0x01, 0x02, 0x00}, 3, 0},
    {0xDE, (uint8_t[]){0x00}, 1, 0},
};

static esp_err_t panel_jd9853_del(esp_lcd_panel_t *panel) {
    jd9853_panel_t *jd = __containerof(panel, jd9853_panel_t, base);
    if (jd->reset_gpio_num >= 0) {
        gpio_reset_pin(jd->reset_gpio_num);
    }
    free(jd);
    return ESP_OK;
}

static esp_err_t panel_jd9853_reset(esp_lcd_panel_t *panel) {
    jd9853_panel_t *jd = __containerof(panel, jd9853_panel_t, base);
    if (jd->reset_gpio_num >= 0) {
        gpio_set_level(jd->reset_gpio_num, jd->reset_level);
        vTaskDelay(pdMS_TO_TICKS(10));
        gpio_set_level(jd->reset_gpio_num, !jd->reset_level);
        vTaskDelay(pdMS_TO_TICKS(120));
    } else {
        esp_lcd_panel_io_tx_param(jd->io, LCD_CMD_SWRESET, NULL, 0);
        vTaskDelay(pdMS_TO_TICKS(120));
    }
    return ESP_OK;
}

static esp_err_t panel_jd9853_init(esp_lcd_panel_t *panel) {
    jd9853_panel_t *jd = __containerof(panel, jd9853_panel_t, base);
    esp_lcd_panel_io_handle_t io = jd->io;

    const size_t num_cmds = sizeof(vendor_specific_init_default) / sizeof(jd9853_lcd_init_cmd_t);
    for (size_t i = 0; i < num_cmds; i++) {
        esp_lcd_panel_io_tx_param(io, vendor_specific_init_default[i].cmd,
                                  vendor_specific_init_default[i].data,
                                  vendor_specific_init_default[i].data_bytes);
        if (vendor_specific_init_default[i].delay_ms > 0) {
            vTaskDelay(pdMS_TO_TICKS(vendor_specific_init_default[i].delay_ms));
        }
    }
    esp_lcd_panel_io_tx_param(io, LCD_CMD_MADCTL, (uint8_t[]){jd->madctl_val}, 1);
    esp_lcd_panel_io_tx_param(io, LCD_CMD_COLMOD, (uint8_t[]){jd->colmod_val}, 1);
    esp_lcd_panel_io_tx_param(io, LCD_CMD_SLPOUT, NULL, 0);
    vTaskDelay(pdMS_TO_TICKS(120));
    esp_lcd_panel_io_tx_param(io, LCD_CMD_DISPON, NULL, 0);
    vTaskDelay(pdMS_TO_TICKS(20));
    return ESP_OK;
}

static esp_err_t panel_jd9853_draw_bitmap(esp_lcd_panel_t *panel, int x_start, int y_start, int x_end, int y_end, const void *color_data) {
    jd9853_panel_t *jd = __containerof(panel, jd9853_panel_t, base);
    assert((x_start < x_end) && (y_start < y_end));

    x_start += jd->x_gap;
    x_end += jd->x_gap;
    y_start += jd->y_gap;
    y_end += jd->y_gap;

    esp_lcd_panel_io_tx_param(jd->io, LCD_CMD_CASET, (uint8_t[]){
        (x_start >> 8) & 0xFF, x_start & 0xFF,
        ((x_end - 1) >> 8) & 0xFF, (x_end - 1) & 0xFF,
    }, 4);
    esp_lcd_panel_io_tx_param(jd->io, LCD_CMD_RASET, (uint8_t[]){
        (y_start >> 8) & 0xFF, y_start & 0xFF,
        ((y_end - 1) >> 8) & 0xFF, (y_end - 1) & 0xFF,
    }, 4);

    size_t len = (x_end - x_start) * (y_end - y_start) * jd->fb_bits_per_pixel / 8;
    esp_lcd_panel_io_tx_color(jd->io, LCD_CMD_RAMWR, color_data, len);
    return ESP_OK;
}

static esp_err_t panel_jd9853_invert_color(esp_lcd_panel_t *panel, bool invert_color_data) {
    jd9853_panel_t *jd = __containerof(panel, jd9853_panel_t, base);
    esp_lcd_panel_io_tx_param(jd->io, invert_color_data ? LCD_CMD_INVON : LCD_CMD_INVOFF, NULL, 0);
    return ESP_OK;
}

static esp_err_t panel_jd9853_mirror(esp_lcd_panel_t *panel, bool mirror_x, bool mirror_y) {
    jd9853_panel_t *jd = __containerof(panel, jd9853_panel_t, base);
    if (mirror_x) jd->madctl_val |= LCD_CMD_MX_BIT;
    else jd->madctl_val &= ~LCD_CMD_MX_BIT;
    if (mirror_y) jd->madctl_val |= LCD_CMD_MY_BIT;
    else jd->madctl_val &= ~LCD_CMD_MY_BIT;
    esp_lcd_panel_io_tx_param(jd->io, LCD_CMD_MADCTL, (uint8_t[]){jd->madctl_val}, 1);
    return ESP_OK;
}

static esp_err_t panel_jd9853_swap_xy(esp_lcd_panel_t *panel, bool swap_axes) {
    jd9853_panel_t *jd = __containerof(panel, jd9853_panel_t, base);
    if (swap_axes) jd->madctl_val |= LCD_CMD_MV_BIT;
    else jd->madctl_val &= ~LCD_CMD_MV_BIT;
    esp_lcd_panel_io_tx_param(jd->io, LCD_CMD_MADCTL, (uint8_t[]){jd->madctl_val}, 1);
    return ESP_OK;
}

static esp_err_t panel_jd9853_set_gap(esp_lcd_panel_t *panel, int x_gap, int y_gap) {
    jd9853_panel_t *jd = __containerof(panel, jd9853_panel_t, base);
    jd->x_gap = x_gap;
    jd->y_gap = y_gap;
    return ESP_OK;
}

static esp_err_t panel_jd9853_disp_on_off(esp_lcd_panel_t *panel, bool on_off) {
    jd9853_panel_t *jd = __containerof(panel, jd9853_panel_t, base);
    esp_lcd_panel_io_tx_param(jd->io, on_off ? LCD_CMD_DISPON : LCD_CMD_DISPOFF, NULL, 0);
    return ESP_OK;
}

esp_err_t esp_lcd_new_panel_jd9853(const esp_lcd_panel_io_handle_t io, const esp_lcd_panel_dev_config_t *panel_dev_config, esp_lcd_panel_handle_t *ret_panel) {
    jd9853_panel_t *jd = calloc(1, sizeof(jd9853_panel_t));
    ESP_RETURN_ON_FALSE(jd, ESP_ERR_NO_MEM, TAG, "no mem");

    if (panel_dev_config->reset_gpio_num >= 0) {
        gpio_config_t io_conf = {
            .mode = GPIO_MODE_OUTPUT,
            .pin_bit_mask = 1ULL << panel_dev_config->reset_gpio_num,
        };
        gpio_config(&io_conf);
    }

    jd->madctl_val = (panel_dev_config->rgb_ele_order == LCD_RGB_ELEMENT_ORDER_BGR) ? LCD_CMD_BGR_BIT : 0;
    jd->colmod_val = 0x55;
    jd->fb_bits_per_pixel = 16;
    jd->io = io;
    jd->reset_gpio_num = panel_dev_config->reset_gpio_num;
    jd->reset_level = panel_dev_config->flags.reset_active_high;

    jd->base.del = panel_jd9853_del;
    jd->base.reset = panel_jd9853_reset;
    jd->base.init = panel_jd9853_init;
    jd->base.draw_bitmap = panel_jd9853_draw_bitmap;
    jd->base.invert_color = panel_jd9853_invert_color;
    jd->base.set_gap = panel_jd9853_set_gap;
    jd->base.mirror = panel_jd9853_mirror;
    jd->base.swap_xy = panel_jd9853_swap_xy;
    jd->base.disp_on_off = panel_jd9853_disp_on_off;

    *ret_panel = &(jd->base);
    return ESP_OK;
}







