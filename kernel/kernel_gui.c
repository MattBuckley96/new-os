#include "kernel_cursor_icon.h"

#define GUI_MAX_WINDOWS 8
#define GUI_WINDOW_BORDER_PX 4

typedef struct {
    int x;
    int y;
    const char* title;
    VideoBuffer buffer;
} Window;

typedef struct {
    int x;
    int y;
    int width;
    int height;
} Rect;

// TODO: make global desktopState
static Window globalWindows[GUI_MAX_WINDOWS];
static int globalWindowCount;
static VideoBuffer globalDesktop;
static unsigned int globalActiveWindowId;

static inline bool gui_is_point_in_rect(int x, int y, Rect rect)
{
    bool result = (x >= rect.x && x < (rect.x + rect.width) &&
                   y >= rect.y && y < (rect.y + rect.height));
    return result;
}

static inline Rect gui_get_window_menu_rect(unsigned int windowId)
{
    Rect rect = {0};
    if (windowId == -1)
    {
        return rect;
    }
    
    Window* window = &globalWindows[windowId];
    
    int windowBorderPx = GUI_WINDOW_BORDER_PX;
    
    // draw the menu bar
    rect.x = window->x;
    rect.y = window->y;
    rect.width = window->buffer.width + (windowBorderPx*2);
    rect.height = 24;
    return rect;
}

static inline Rect gui_get_window_rect(unsigned int windowId)
{
    Rect rect = {0};
    if (windowId == -1)
    {
        return rect;
    }
    
    Window* window = &globalWindows[windowId];
    
    int windowBorderPx = GUI_WINDOW_BORDER_PX;
    
    rect.x = window->x;
    rect.y = window->y;
    rect.width = window->buffer.width + (windowBorderPx*2);
    rect.height = window->buffer.height + (windowBorderPx*2) + 24;
    return rect;
}

static void gui_draw_window(VideoBuffer* buffer, unsigned int windowId)
{
    if (windowId == -1)
    {
        return;
    }
    
    Window* window = &globalWindows[windowId];
    
    int windowBorderPx = GUI_WINDOW_BORDER_PX;
    
    int windowTotalWidth = window->buffer.width + (windowBorderPx*2);
    
    // draw the menu bar
    int windowMenuBarWidth = windowTotalWidth;
    int windowMenuBarHeight = 24;
    int windowMenuBarX = window->x;
    int windowMenuBarY = window->y;
    
    // 0x0086CED2
#if 0
    gfx_draw_rect(buffer,
                  windowMenuBarX, windowMenuBarY,
                  windowMenuBarWidth, windowMenuBarHeight,
                  0x0086CED2);
#endif
    
#if 1
    if (windowId == globalActiveWindowId)
    {
        gfx_draw_gradient(buffer,
                          windowMenuBarX, windowMenuBarY,
                          windowMenuBarWidth, windowMenuBarHeight,
                          0x00FF00FF, 0x00FFFF00);
    }
    else
    {
        gfx_draw_gradient(buffer,
                          windowMenuBarX, windowMenuBarY,
                          windowMenuBarWidth, windowMenuBarHeight,
                          0x00696969, 0x00E3E3E3);
    }
#endif
    
    gfx_draw_text(buffer,
                  window->title,
                  windowMenuBarX + windowBorderPx + 2,
                  windowMenuBarY + 4,
                  2,
                  0x00FFFFFF);
    
    // draw the window frame
    int windowFrameX = window->x;
    int windowFrameY = window->y + windowMenuBarHeight;
    int windowFrameWidth = windowTotalWidth;
    int windowFrameHeight = window->buffer.height + (windowBorderPx*2);
    
#if 1
    gfx_draw_rect(buffer,
                  windowFrameX, windowFrameY,
                  windowFrameWidth, windowFrameHeight,
                  0x00AAAAAA);
#endif
    
#if 0
    gfx_draw_rect(buffer,
                  (windowMenuBarX + windowMenuBarWidth) - windowBorderPx - 16,
                  windowMenuBarY + 4,
                  16, 16,
                  0x00AAAAAA);
#endif
    
    int windowBufferX = windowFrameX + windowBorderPx;
    int windowBufferY = windowFrameY + windowBorderPx;
    gfx_blit_buffer(buffer, &window->buffer, windowBufferX, windowBufferY);
}

unsigned int gui_create_window(int width, int height, const char* title)
{
    if (globalWindowCount >= GUI_MAX_WINDOWS)
    {
        // TODO: maybe make this 0 instead of -1
        return -1;
    }
    
    int windowIndex = globalWindowCount++;
    
    Window* window = &globalWindows[windowIndex];
    window->title = title;
    window->buffer.width = width;
    window->buffer.height = height;
    Rect windowRect = gui_get_window_rect(windowIndex);
    window->x = (globalDesktop.width/2) - (windowRect.width/2);
    window->y = (globalDesktop.height/2) - (windowRect.height/2);
    
    window->buffer.memory = kernel_alloc(window->buffer.width*window->buffer.height*4);
    globalActiveWindowId = windowIndex;
    
    return windowIndex;
}
