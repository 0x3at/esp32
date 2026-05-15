#include <Arduino.h>
#include <driver/i2s_std.h>

// Milestone 6 — USB Audio Class microphone (SCAFFOLD — UAC not yet wired up).
//
// What this file IS:
//   - I2S capture pipeline carried over from M5 (validates the audio source).
//   - Build target for [env:uac-mic] (ARDUINO_USB_MODE=0, CDC off) so we know
//     the TinyUSB-device build path compiles and links on this platform.
//   - Heartbeat + sample-rate stats printed to the UART port (UART0).
//
// What this file is NOT (yet):
//   - A working UAC device. macOS will NOT see this as a microphone after
//     flashing. The UAC1 descriptor + isochronous IN endpoint + USB task
//     plumbing all still need to be authored — best done with hardware in
//     the loop, using TinyUSB's tusb_audio example as the reference.
//
// Why this exists as a separate scaffold step:
//   - The single biggest UAC failure mode is mismatched sample rates /
//     malformed descriptors. Validating the I2S source + TinyUSB build path
//     in isolation makes the eventual descriptor-debug session tractable.
//
// Next steps to make this real:
//   1. Add tusb_config.h override with CFG_TUD_AUDIO=1 + macros tuned to
//      our buffer sizes (often via a custom lib/ folder).
//   2. Author tusb_audio_descriptors.c (UAC1, mono, 16-bit, 16 kHz).
//   3. Wire tud_audio_tx_done_pre_load_cb() to drain a ring buffer that
//      the I2S RX task fills.
//   4. Cross-check sample-rate alignment on real hardware; expect to
//      iterate on the descriptor.

static constexpr gpio_num_t I2S_BCLK     = GPIO_NUM_4;
static constexpr gpio_num_t I2S_WS       = GPIO_NUM_5;
static constexpr gpio_num_t I2S_DIN      = GPIO_NUM_6;
static constexpr uint32_t   SAMPLE_RATE  = 16000;
static constexpr size_t     WINDOW       = 1000;

static i2s_chan_handle_t rx_chan = nullptr;

static bool setup_i2s() {
  i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
  if (i2s_new_channel(&chan_cfg, nullptr, &rx_chan) != ESP_OK) return false;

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
  if (i2s_channel_init_std_mode(rx_chan, &std_cfg) != ESP_OK) return false;
  if (i2s_channel_enable(rx_chan) != ESP_OK) return false;
  return true;
}

void setup() {
  // Serial goes to UART0 here (USB port reserved for the future UAC device).
  // Plug the second USB-C cable into the "UART" port to see this output.
  Serial.begin(115200);
  delay(500);

  Serial.println("M6 scaffold: I2S capture up; UAC descriptor work pending");

  if (!setup_i2s()) {
    Serial.println("I2S init FAILED — check wiring (BCLK=4, WS=5, SD=6, L/R=GND)");
    while (1) delay(1000);
  }
  Serial.println("I2S RX channel ready at 16 kHz mono");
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

  int16_t mn = INT16_MAX, mx = INT16_MIN;
  int32_t sum_abs = 0;
  for (size_t i = 0; i < n; ++i) {
    int16_t s = buf[i];
    if (s < mn) mn = s;
    if (s > mx) mx = s;
    sum_abs += abs(s);
  }
  Serial.printf("I2S window: min=%6d max=%6d range=%6d avg|s|=%5ld  (n=%u)\n",
                mn, mx, mx - mn, (long)(sum_abs / (long)n), (unsigned)n);

  // TODO(M6): push `buf` into a ring buffer that tud_audio_tx_done_pre_load_cb()
  //           drains. Until that path is wired, the samples just get logged.
}
