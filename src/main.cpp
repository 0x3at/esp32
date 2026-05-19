#include <Arduino.h>
#include <driver/i2s_std.h>

// Milestone 5 — INMP441 I2S microphone, raw sample stats.
//
// INMP441 wiring (project default):
//   VDD  -> 3V3
//   GND  -> GND
//   L/R  -> GND   (left channel)
//   SCK  -> GPIO4 (BCLK)
//   WS   -> GPIO5 (LRCLK)
//   SD   -> GPIO6 (data in)
//
// Reads 16-bit mono samples at 16 kHz and prints min/max/range/avg-abs.
// Uses the IDF v5 std I2S driver directly because this platform's bundled
// Arduino-ESP32 ships only the legacy I2S library, not the v3 ESP_I2S class.
// (Functionally equivalent — same I2S peripheral, same wiring.)
static constexpr gpio_num_t  I2S_BCLK     = GPIO_NUM_4;
static constexpr gpio_num_t  I2S_WS       = GPIO_NUM_5;
static constexpr gpio_num_t  I2S_DIN      = GPIO_NUM_6;
static constexpr uint32_t    SAMPLE_RATE  = 16000;
static constexpr size_t      WINDOW       = 1000;

static i2s_chan_handle_t rx_chan = nullptr;

void setup() {
  Serial.begin(115200);
  delay(500);

  i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
  if (i2s_new_channel(&chan_cfg, nullptr, &rx_chan) != ESP_OK) {
    Serial.println("i2s_new_channel failed");
    while (1) delay(1000);
  }

  i2s_std_config_t std_cfg = {
    .clk_cfg  = I2S_STD_CLK_DEFAULT_CONFIG(SAMPLE_RATE),
    .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO),
    .gpio_cfg = {
      .mclk = I2S_GPIO_UNUSED,
      .bclk = I2S_BCLK,
      .ws   = I2S_WS,
      .dout = I2S_GPIO_UNUSED,
      .din  = I2S_DIN,
      .invert_flags = { .mclk_inv = false, .bclk_inv = false, .ws_inv = false },
    },
  };
  if (i2s_channel_init_std_mode(rx_chan, &std_cfg) != ESP_OK) {
    Serial.println("i2s_channel_init_std_mode failed");
    while (1) delay(1000);
  }
  if (i2s_channel_enable(rx_chan) != ESP_OK) {
    Serial.println("i2s_channel_enable failed");
    while (1) delay(1000);
  }

  Serial.println("M5: INMP441 ready, 16kHz mono, stats every 1000 samples");
}

void loop() {
  int16_t buf[WINDOW];
  size_t  bytes_read = 0;
  if (i2s_channel_read(rx_chan, buf, sizeof(buf), &bytes_read, pdMS_TO_TICKS(200)) != ESP_OK) {
    Serial.println("i2s_channel_read timeout");
    return;
  }
  size_t n = bytes_read / sizeof(int16_t);
  if (n == 0) return;

  int16_t mn = INT16_MAX;
  int16_t mx = INT16_MIN;
  int32_t sum_abs = 0;
  for (size_t i = 0; i < n; ++i) {
    int16_t s = buf[i];
    if (s < mn) mn = s;
    if (s > mx) mx = s;
    sum_abs += abs(s);
  }
  Serial.printf("min=%6d  max=%6d  range=%6d  avg|s|=%5ld  (n=%u)\n",
                mn, mx, mx - mn, (long)(sum_abs / (long)n), (unsigned)n);
}
