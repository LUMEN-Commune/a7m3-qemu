#ifndef A7M3_UI_PREVIEW_COMPOSITOR_H
#define A7M3_UI_PREVIEW_COMPOSITOR_H

#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

enum {
    UI_PREVIEW_WIDTH = 640,
    UI_PREVIEW_HEIGHT = 480,
    UI_PREVIEW_PIXELS = UI_PREVIEW_WIDTH * UI_PREVIEW_HEIGHT,
    UI_PREVIEW_OSD_BYTES = UI_PREVIEW_PIXELS * 2,
    UI_PREVIEW_RGB_BYTES = UI_PREVIEW_PIXELS * 3,
    UI_PREVIEW_PPM_HEADER_BYTES = 15,
    UI_PREVIEW_PPM_BYTES = UI_PREVIEW_PPM_HEADER_BYTES + UI_PREVIEW_RGB_BYTES
};

/* This is produced at guest startup by the virtual sensor character device.
 * /usr/share/a7-pc-sensor/preview.ppm is reference evidence only. */
#define UI_PREVIEW_PATH "/tmp/a7-pc-sensor.ppm"
#define UI_PREVIEW_RGB_FNV1A64 UINT64_C(0x777a2e5ff99444d1)

struct ui_preview_asset {
    void *mapping;
    size_t mapping_bytes;
    const unsigned char *rgb;
    uint64_t rgb_fingerprint;
};

struct ui_preview_composite_result {
    unsigned width, height;
    unsigned applied;
    unsigned transparent_pixels;
    unsigned partial_alpha_pixels;
    unsigned opaque_pixels;
    uint64_t camera_rgb_fingerprint;
    uint64_t osd_rgba4444_fingerprint;
    uint64_t output_rgba4444_fingerprint;
};

static inline uint64_t ui_preview_fnv1a64(const unsigned char *data, size_t bytes)
{
    uint64_t value = UINT64_C(0xcbf29ce484222325);
    if (!data && bytes) return 0;
    for (size_t i = 0; i < bytes; ++i)
        value = (value ^ data[i]) * UINT64_C(0x100000001b3);
    return value;
}

static inline int ui_preview_parse_ppm(const unsigned char *file, size_t bytes,
                                       const unsigned char **rgb)
{
    static const unsigned char header[UI_PREVIEW_PPM_HEADER_BYTES] =
        "P6\n640 480\n255\n";
    if (!file || !rgb || bytes != UI_PREVIEW_PPM_BYTES ||
        memcmp(file, header, sizeof header)) return -5;
    *rgb = file + sizeof header;
    return 0;
}

static inline int ui_preview_asset_open(struct ui_preview_asset *asset, const char *path)
{
    if (!asset || !path || asset->mapping) return -5;
    int fd = open(path, O_RDONLY | O_CLOEXEC | O_NOFOLLOW);
    if (fd < 0) return -5;
    struct stat st;
    int status = fstat(fd, &st);
    if (status || !S_ISREG(st.st_mode) || st.st_size != UI_PREVIEW_PPM_BYTES) {
        close(fd);
        return -5;
    }
    void *mapping = mmap(NULL, UI_PREVIEW_PPM_BYTES, PROT_READ, MAP_PRIVATE, fd, 0);
    int saved = errno;
    if (close(fd)) status = -1;
    errno = saved;
    if (mapping == MAP_FAILED || status) {
        if (mapping != MAP_FAILED) munmap(mapping, UI_PREVIEW_PPM_BYTES);
        return -5;
    }
    const unsigned char *rgb = NULL;
    if (ui_preview_parse_ppm(mapping, UI_PREVIEW_PPM_BYTES, &rgb)) {
        munmap(mapping, UI_PREVIEW_PPM_BYTES);
        return -5;
    }
    uint64_t fingerprint = ui_preview_fnv1a64(rgb, UI_PREVIEW_RGB_BYTES);
    if (fingerprint != UI_PREVIEW_RGB_FNV1A64) {
        munmap(mapping, UI_PREVIEW_PPM_BYTES);
        return -5;
    }
    asset->mapping = mapping;
    asset->mapping_bytes = UI_PREVIEW_PPM_BYTES;
    asset->rgb = rgb;
    asset->rgb_fingerprint = fingerprint;
    return 0;
}

static inline int ui_preview_asset_close(struct ui_preview_asset *asset)
{
    if (!asset) return -5;
    int status = 0;
    if (asset->mapping && munmap(asset->mapping, asset->mapping_bytes)) status = -5;
    memset(asset, 0, sizeof *asset);
    return status;
}

static inline int ui_preview_osd_has_transparency(const unsigned char *osd, size_t bytes)
{
    if (!osd || bytes != UI_PREVIEW_OSD_BYTES) return 0;
    for (size_t i = 0; i < UI_PREVIEW_PIXELS; ++i)
        if ((osd[i * 2] & 15) != 15) return 1;
    return 0;
}

/* Compose two named planes in guest memory: bottom is the exact RGB8 sensor
 * preview and top is the native straight-alpha RGBA4444 OSD. Black is never a
 * transparency key. A fully opaque stock menu is byte-for-byte unchanged and
 * does not require the sensor asset. Output is opaque RGBA4444 so the exported
 * guest framebuffer, rather than the Windows viewer, contains the image. */
static inline int ui_preview_composite_rgb8(unsigned char *osd, size_t osd_bytes,
                                            const unsigned char *camera,
                                            size_t camera_bytes,
                                            struct ui_preview_composite_result *result)
{
    if (!osd || !result || osd_bytes != UI_PREVIEW_OSD_BYTES) return -5;
    memset(result, 0, sizeof *result);
    result->width = UI_PREVIEW_WIDTH;
    result->height = UI_PREVIEW_HEIGHT;
    result->osd_rgba4444_fingerprint = ui_preview_fnv1a64(osd, osd_bytes);

    unsigned needs_camera = 0;
    for (size_t i = 0; i < UI_PREVIEW_PIXELS; ++i) {
        unsigned alpha = osd[i * 2] & 15;
        if (!alpha) ++result->transparent_pixels;
        else if (alpha == 15) ++result->opaque_pixels;
        else ++result->partial_alpha_pixels;
        needs_camera |= alpha != 15;
    }
    if (!needs_camera) {
        result->output_rgba4444_fingerprint = result->osd_rgba4444_fingerprint;
        return 0;
    }
    if (!camera || camera_bytes != UI_PREVIEW_RGB_BYTES) return -5;
    result->camera_rgb_fingerprint = ui_preview_fnv1a64(camera, camera_bytes);
    if (result->camera_rgb_fingerprint != UI_PREVIEW_RGB_FNV1A64) return -5;

    for (size_t i = 0; i < UI_PREVIEW_PIXELS; ++i) {
        uint16_t word = (uint16_t)(osd[i * 2] | (uint16_t)osd[i * 2 + 1] << 8);
        unsigned alpha = word & 15;
        if (alpha != 15) {
            unsigned out[3];
            const unsigned char *under = camera + i * 3;
            for (unsigned channel = 0; channel < 3; ++channel) {
                unsigned nibble = (word >> (12 - channel * 4)) & 15;
                unsigned foreground = nibble * 17;
                unsigned blended = (foreground * alpha +
                                    under[channel] * (15 - alpha) + 7) / 15;
                out[channel] = blended >> 4;
            }
            word = (uint16_t)((out[0] << 12) | (out[1] << 8) |
                              (out[2] << 4) | 15);
            osd[i * 2] = (unsigned char)word;
            osd[i * 2 + 1] = (unsigned char)(word >> 8);
        }
    }
    result->applied = 1;
    result->output_rgba4444_fingerprint = ui_preview_fnv1a64(osd, osd_bytes);
    return 0;
}

#endif
