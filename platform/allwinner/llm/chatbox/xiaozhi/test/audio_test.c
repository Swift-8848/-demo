/*
 * Copyright (c) 2019-2025 Allwinner Technology Co., Ltd. ALL rights reserved.
 *
 * Allwinner is a trademark of Allwinner Technology Co.,Ltd., registered in
 * the people's Republic of China and other countries.
 * All Allwinner Technology Co.,Ltd. trademarks are used with permission.
 *
 * DISCLAIMER
 * THIRD PARTY LICENCES MAY BE REQUIRED TO IMPLEMENT THE SOLUTION/PRODUCT.
 * IF YOU NEED TO INTEGRATE THIRD PARTY’S TECHNOLOGY (SONY, DTS, DOLBY, AVS OR MPEGLA, ETC.)
 * IN ALLWINNERS’SDK OR PRODUCTS, YOU SHALL BE SOLELY RESPONSIBLE TO OBTAIN
 * ALL APPROPRIATELY REQUIRED THIRD PARTY LICENCES.
 * ALLWINNER SHALL HAVE NO WARRANTY, INDEMNITY OR OTHER OBLIGATIONS WITH RESPECT TO MATTERS
 * COVERED UNDER ANY REQUIRED THIRD PARTY LICENSE.
 * YOU ARE SOLELY RESPONSIBLE FOR YOUR USAGE OF THIRD PARTY’S TECHNOLOGY.
 *
 *
 * THIS SOFTWARE IS PROVIDED BY ALLWINNER"AS IS" AND TO THE MAXIMUM EXTENT
 * PERMITTED BY LAW, ALLWINNER EXPRESSLY DISCLAIMS ALL WARRANTIES OF ANY KIND,
 * WHETHER EXPRESS, IMPLIED OR STATUTORY, INCLUDING WITHOUT LIMITATION REGARDING
 * THE TITLE, NON-INFRINGEMENT, ACCURACY, CONDITION, COMPLETENESS, PERFORMANCE
 * OR MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE.
 * IN NO EVENT SHALL ALLWINNER BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
 * NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS, OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT,
 * STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED
 * OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include <getopt.h>
#include <signal.h>
#include <stdbool.h>
#include <time.h>
#include <unistd.h>

#include "audio_codec.h"
#include "log.h"
#include "opus_wraper.h"

// Default audio configuration
#define AUDIO_TEST_SAMPLE 16000   // 16kHz sample rate
#define AUDIO_TEST_CHANNEL 1      // Mono channel
#define OPUS_MAX_DATA_DURA 60     // 20ms frame duration for Opus
#define DEFAULT_TEST_DURATION 30  // Default test duration in seconds

static struct audio_codec *g_codec_test = NULL;
static struct opus_wraper_decoder *g_opus_decoder = NULL;
static struct opus_wraper_encoder *g_opus_encoder = NULL;
static volatile bool g_running = true;  // Flag for main loop control

/**
 * @brief Signal handler for graceful shutdown
 * @param sig Signal number (unused)
 */
static void handle_signal(int sig)
{
    (void)sig;  // Explicitly mark unused parameter
    g_running = false;
    CHATBOX_INFO("Signal received, shutting down...\n");
}

/**
 * @brief Callback for raw PCM audio data
 * @param data Pointer to PCM data buffer
 * @param size Size of data in bytes
 * @param is_vad Voice activity detection flag (unused)
 * @return Always returns 0
 */
static int audio_raw_callback(uint8_t *data, int size, int is_vad)
{
    (void)is_vad;  // Explicitly mark unused parameter

    if (g_codec_test != NULL) {
        audio_codec_output_data(g_codec_test, data, size);
    }
    return 0;
}

/**
 * @brief Callback for decoded Opus audio data
 * @param opus_data Pointer to encoded Opus data
 * @param opus_size Size of Opus data in bytes
 */
static void opus_decode_callback(uint8_t *opus_data, size_t opus_size)
{
    uint8_t pcm_buffer[1024];  // Buffer for decoded PCM data
    size_t decoded_size = 0;   // Size of decoded data

    if (g_opus_decoder) {
        opus_wraper_decoder_decode(g_opus_decoder, opus_data, opus_size, pcm_buffer,
                                   sizeof(pcm_buffer), &decoded_size);
        audio_codec_output_data(g_codec_test, pcm_buffer, decoded_size);
    }
}

/**
 * @brief Callback for Opus encoded audio data
 * @param data Pointer to PCM data to be encoded
 * @param size Size of PCM data in bytes
 * @param is_vad Voice activity detection flag (unused)
 * @return Always returns 0
 */
static int audio_opus_callback(uint8_t *data, int size, int is_vad)
{
    (void)is_vad;  // Explicitly mark unused parameter

    if (g_opus_encoder) {
        opus_wraper_encoder_encode(g_opus_encoder, data, size, opus_decode_callback);
    }
    return 0;
}

/**
 * @brief Initialize audio test components
 * @param use_opus Whether to use Opus encoding
 * @return 0 on success, -1 on failure
 */
static int init_audio_test(bool use_opus)
{
    // Initialize Opus codec if requested
    if (use_opus) {
        g_opus_decoder =
            opus_wraper_decoder_create(AUDIO_TEST_SAMPLE, AUDIO_TEST_CHANNEL, OPUS_MAX_DATA_DURA);
        if (!g_opus_decoder) {
            CHATBOX_ERROR("Failed to create Opus decoder\n");
            return -1;
        }

        g_opus_encoder =
            opus_wraper_encoder_create(AUDIO_TEST_SAMPLE, AUDIO_TEST_CHANNEL, OPUS_MAX_DATA_DURA);
        if (!g_opus_encoder) {
            CHATBOX_ERROR("Failed to create Opus encoder\n");
            opus_wraper_decoder_destroy(g_opus_decoder);
            return -1;
        }
    }

    // Initialize audio codec with appropriate callback
    g_codec_test =
        audio_codec_init(AUDIO_TEST_SAMPLE, AUDIO_TEST_CHANNEL, AUDIO_TEST_SAMPLE,
                         AUDIO_TEST_CHANNEL, use_opus ? audio_opus_callback : audio_raw_callback);

    if (!g_codec_test) {
        CHATBOX_ERROR("Failed to initialize audio codec\n");
        if (use_opus) {
            opus_wraper_decoder_destroy(g_opus_decoder);
            opus_wraper_encoder_destroy(g_opus_encoder);
        }
        return -1;
    }

    return 0;
}

/**
 * @brief Clean up audio test resources
 */
static void cleanup_audio_test(void)
{
    CHATBOX_DEBUG("Cleaning up audio resources\n");

    // Stop and release audio codec
    if (g_codec_test) {
        audio_codec_stop_input(g_codec_test);
        audio_codec_stop_output(g_codec_test);
        audio_codec_deinit(g_codec_test);
        g_codec_test = NULL;
    }

    // Release Opus resources
    if (g_opus_decoder) {
        opus_wraper_decoder_destroy(g_opus_decoder);
        g_opus_decoder = NULL;
    }

    if (g_opus_encoder) {
        opus_wraper_encoder_destroy(g_opus_encoder);
        g_opus_encoder = NULL;
    }
}

/**
 * @brief Run the audio test
 * @param use_opus Whether to use Opus encoding
 * @param duration Test duration in seconds
 */
static void run_audio_test(bool use_opus, int duration)
{
    // Set up signal handlers for graceful shutdown
    signal(SIGINT, handle_signal);   // Ctrl+C
    signal(SIGTERM, handle_signal);  // Termination request

    CHATBOX_INFO("Starting %s audio test for %d seconds\n", use_opus ? "Opus encoded" : "raw PCM",
                 duration);

    // Start audio processing
    audio_codec_start_output(g_codec_test);
    audio_codec_start_input(g_codec_test);

    // Main test loop
    time_t start_time = time(NULL);
    while (g_running && (time(NULL) - start_time < duration)) {
        sleep(1);
    }

    CHATBOX_INFO("Audio test completed\n");
}

/**
 * @brief Print usage information
 * @param program_name Name of the executable
 */
static void print_usage(const char *program_name)
{
    printf("\nAudio Test Application\n\n");
    printf("Usage: %s [options]\n\n", program_name);
    printf("Options:\n");
    printf("  -e, --encode <0|1>   Enable Opus encoding (1) or use raw PCM (0)\n");
    printf("  -s, --seconds <N>    Test duration in seconds (default: %d)\n",
           DEFAULT_TEST_DURATION);
    printf("  -h, --help           Show this help message\n\n");
    printf("Examples:\n");
    printf("  %s -e 1 -s 60    # Test Opus encoding for 60 seconds\n", program_name);
    printf("  %s -e 0          # Test raw PCM for default %d seconds\n", program_name,
           DEFAULT_TEST_DURATION);
    printf("\n");
}

/**
 * @brief Main test command handler
 * @param argc Argument count
 * @param argv Argument vector
 * @return 0 on success, -1 on failure
 */
static int cmd_audio_test(int argc, char *argv[])
{
    bool use_opus = false;
    int test_duration = DEFAULT_TEST_DURATION;
    int opt;

    // Command line options definition
    static struct option long_options[] = {
        {"encode", required_argument, 0, 'e'},
        {"seconds", required_argument, 0, 's'},
        {"help", no_argument, 0, 'h'},
        {0, 0, 0, 0}  // Terminator
    };

    // Parse command line options
    while ((opt = getopt_long(argc, argv, "e:s:h", long_options, NULL)) != -1) {
        switch (opt) {
        case 'e':  // Encoding option
            use_opus = (atoi(optarg) == 1);
            break;
        case 's':  // Duration option
            test_duration = atoi(optarg);
            if (test_duration <= 0) {
                CHATBOX_ERROR("Invalid duration: %s (must be > 0)\n", optarg);
                return -1;
            }
            break;
        case 'h':  // Help option
            print_usage(argv[0]);
            return 0;
        default:  // Invalid option
            print_usage(argv[0]);
            return -1;
        }
    }

    // Initialize test environment
    if (init_audio_test(use_opus) != 0) {
        return -1;
    }

    // Run the test
    run_audio_test(use_opus, test_duration);

    // Clean up resources
    cleanup_audio_test();

    return 0;
}

/**
 * @brief Application entry point
 * @param argc Argument count
 * @param argv Argument vector
 * @return 0 on success, -1 on failure
 */
int main(int argc, char *argv[])
{
    CHATBOX_INFO("Audio Test Application Starting\n");
    int ret = cmd_audio_test(argc, argv);
    CHATBOX_INFO("Audio Test Application Exiting (%s)\n", ret == 0 ? "Success" : "Failure");
    return ret;
}