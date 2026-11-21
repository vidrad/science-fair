#include <driver/i2s.h>

// Your ESP32 I2S Pin Definitions
#define I2S_SCK 32
#define I2S_WS  25
#define I2S_SD  33
#define I2S_PORT I2S_NUM_0

// Buffer length for reading audio samples
#define BUFFER_LEN 64

// Adjust this threshold based on your room's background noise
const int SOUND_THRESHOLD = 20; 

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("INMP441 I2S Sound Test Starting...");

  // Configure I2S
  const i2s_config_t i2s_config = {
    .mode = i2s_mode_t(I2S_MODE_MASTER | I2S_MODE_RX),
    .sample_rate = 16000,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
    .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT, // Matches L/R connected to GND
    .communication_format = i2s_comm_format_t(I2S_COMM_FORMAT_STAND_I2S),
    .intr_alloc_flags = 0,
    .dma_buf_count = 8,
    .dma_buf_len = BUFFER_LEN,
    .use_apll = false
  };

  // Set I2S Pins
  const i2s_pin_config_t pin_config = {
    .bck_io_num = I2S_SCK,
    .ws_io_num = I2S_WS,
    .data_out_num = -1, // Not needed for a microphone
    .data_in_num = I2S_SD
  };

  // Install and start the I2S driver
  i2s_driver_install(I2S_PORT, &i2s_config, 0, NULL);
  i2s_set_pin(I2S_PORT, &pin_config);
  i2s_zero_dma_buffer(I2S_PORT);
}

void loop() {
  int16_t sBuffer[BUFFER_LEN];
  size_t bytesIn = 0;

  // Read audio samples from the I2S buffer
  esp_err_t result = i2s_read(I2S_PORT, &sBuffer, sizeof(sBuffer), &bytesIn, portMAX_DELAY);

  if (result == ESP_OK && bytesIn > 0) {
    int samplesRead = bytesIn / 2;
    long sum = 0;

    // Calculate the average volume (amplitude) of the samples
    for (int i = 0; i < samplesRead; i++) {
      sum += abs(sBuffer[i]);
    }
    int averageAmplitude = sum / samplesRead;

    // Print the raw volume level alongside the status so you can tune SOUND_THRESHOLD
    Serial.print("Level: ");
    Serial.print(averageAmplitude);
    Serial.print(" | ");

    if (averageAmplitude > SOUND_THRESHOLD) {
      Serial.println("🔊 Sound Threshold Triggered!");
    } else {
      Serial.println("🤫 Quiet...");
    }
  }
  
  delay(100);
}
