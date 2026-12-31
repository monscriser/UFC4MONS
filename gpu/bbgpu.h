/* C interface of the GPU library (gpu/): shadPS4's Liverpool/Vulkan video core,
 * GnmDriver, VideoOut and kernel event queues, adapted to the native loader. */
#ifndef BBGPU_H
#define BBGPU_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
    const char *title;          /* window title */
    const char *serial;         /* CUSA id, names the pipeline cache */
    const char *user_dir;       /* pipeline cache/logs directory */
    uint32_t sdk_version;       /* from the eboot's procparam */
    uint32_t psf_attributes;    /* param.sfo ATTRIBUTE */
    int32_t width, height;      /* initial window size */
    const char *icon;           /* window icon: the game's sce_sys/icon0.png (may be NULL) */
} BbGpuConfig;
/* Registers kernel event queues (needed with or without graphics). */
void bbgpu_register_kernel(void);
/* Creates window, Vulkan device, presenter and GPU command processor. */
int bbgpu_init(const BbGpuConfig *config);
/* The launcher's "Prepare shaders" (BB_SHADERS_ONLY=1), in place of bbgpu_init: builds the pipelines of
 * BB_RECIPES from the shaders in the files of `game`, with no window and without running it. Does not
 * return: exit code 0, or 3 when the files have no shaders. */
void bbgpu_prepare_shaders(const BbGpuConfig *config, const char *game);
/* Function for an imported NID ("NID#lib#mod"), or 0 when the GPU library does not provide it. */
uintptr_t bbgpu_resolve(const char *scoped_nid);
/* Called first by the loader's SIGSEGV handler: 1 when a GPU page-tracking fault was handled. */
int bbgpu_handle_fault(void *ucontext, void *address);
/* ufc3 (BB_WRITE_STEP): the single-step trap after a write on a GPU-written page; 0 if not ours. */
int bbgpu_handle_step(void *context);
/* BB_WRITE_LOG=1: prints the logged GPU-side writes to guest memory near the fault. */
void bbgpu_dump_guest_writes(void *ucontext);
/* Keyboard text entry through the game window (IME dialog). begin returns 0 when
 * no window exists; poll returns 0 typing, 1 confirmed, 2 cancelled (UTF-8 text). */
int bbgpu_text_input_begin(const char *initial_utf8, const char *prompt_utf8);
int bbgpu_text_input_poll(char *out_utf8, uint64_t size);
/* 1 while the in-game settings menu is open: the game's pad input is held neutral. */
int bbgpu_overlay_captures_input(void);
/* The trophy list over the game. `dates` ("" while locked) are copied. While it is open every pad
 * sample goes to bbgpu_trophies_input: buttons held (1 up, 2 down, 4 page up, 8 page down, 16 close);
 * 0: it is closed and the game gets its input. */
void bbgpu_show_trophies(const char* trophy_file, const char* const* dates, int count);
int bbgpu_trophies_open(void);
void bbgpu_trophies_input(int held);
/* Patches the loaded image before the game runs (image still writable): libGnm entry hooks. */
void bbgpu_patch_image(unsigned char *image, uint64_t size);
/* UFC4MONS Module 14: non-intrusive local trophy unlock toast (zero input capture). */
void bbgpu_notify_trophy(int32_t trophy_id, const char *trophy_file);
/* Exchanges the PlayStation and Xbox pictures of the game's button art, in place (0: not that file). */
int bbgpu_button_art_xbox(unsigned char *swf, uint64_t size);
/* An option of the UFC4MONS entry in the game's menu ("fps", "limit", "aa", "aniso"): its value,
 * after moving to the next one and saving when `advance` is set; -1: cannot change now. */
int bbgpu_menu_option(const char *name, int step);
/* zlib data into out[room]: its size, or 0. */
size_t bbgpu_inflate(const void *data, size_t size, void *out, size_t room);
/* Closes the game as its window's close button does. */
void bbgpu_request_quit(void);
/* Number of symbols registered by the vendored libraries (diagnostics). */
unsigned bbgpu_symbol_count(void);
#ifdef __cplusplus
}
#endif
#endif
