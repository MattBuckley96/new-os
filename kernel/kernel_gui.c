// TODO: make this faster
//   - only redraw if that part of the screen has changed (dirty rects etc.)
//   - vsync?

#include "kernel_cursor_icon.h"

#define GUI_MAX_WINDOWS 8
#define GUI_SCALE 1
#define GUI_WINDOW_BORDER_PX (GUI_SCALE*2)
#define GUI_WINDOW_MENU_HEIGHT ((GLYPH_HEIGHT + 4)*GUI_SCALE)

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

typedef enum {
    CURSOR_STATE_NONE,
    CURSOR_STATE_DRAGGING,
} CursorState;

typedef struct {
    Window windows[GUI_MAX_WINDOWS];
    int windowCount;
    unsigned int activeWindowId;
    VideoBuffer screen;
    CursorState cursorState;
    int lastCursorX;
    int lastCursorY;
    VideoBuffer cursorIcon;
    VideoBuffer wallpaper;
} DesktopState;

static DesktopState globalDesktop = {0};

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
    
    Window* window = &globalDesktop.windows[windowId];
    
    int windowBorderPx = GUI_WINDOW_BORDER_PX;
    
    // draw the menu bar
    rect.x = window->x;
    rect.y = window->y;
    rect.width = window->buffer.width + (windowBorderPx*2);
    rect.height = GUI_WINDOW_MENU_HEIGHT;
    return rect;
}

static inline Rect gui_get_window_rect(unsigned int windowId)
{
    Rect rect = {0};
    if (windowId == -1)
    {
        return rect;
    }
    
    Window* window = &globalDesktop.windows[windowId];
    
    int windowBorderPx = GUI_WINDOW_BORDER_PX;
    
    rect.x = window->x;
    rect.y = window->y;
    rect.width = window->buffer.width + (windowBorderPx*2);
    rect.height = window->buffer.height + (windowBorderPx*2) + GUI_WINDOW_MENU_HEIGHT;
    return rect;
}

static void gui_draw_window(VideoBuffer* buffer, unsigned int windowId)
{
    if (windowId == -1)
    {
        return;
    }
    
    Window* window = &globalDesktop.windows[windowId];
    
    int windowBorderPx = GUI_WINDOW_BORDER_PX;
    
    int windowTotalWidth = window->buffer.width + (windowBorderPx*2);
    
    // draw the menu bar
    int windowMenuBarWidth = windowTotalWidth;
    int windowMenuBarHeight = GUI_WINDOW_MENU_HEIGHT;
    int windowMenuBarX = window->x;
    int windowMenuBarY = window->y;
    
    // 0x0086CED2
#if 0
    if (windowId == globalDesktop.activeWindowId)
    {
        gfx_draw_rect(buffer,
                      windowMenuBarX, windowMenuBarY,
                      windowMenuBarWidth, windowMenuBarHeight,
                      0x0086CED2);
    }
    else
    {
        gfx_draw_rect(buffer,
                      windowMenuBarX, windowMenuBarY,
                      windowMenuBarWidth, windowMenuBarHeight,
                      0x00B9B9B9);
    }
#endif
    
#if 1
    if (windowId == globalDesktop.activeWindowId)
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
                  windowMenuBarX + windowBorderPx + (GUI_SCALE),
                  windowMenuBarY + (2*GUI_SCALE),
                  GUI_SCALE,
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

static unsigned int gui_create_window(int width, int height, const char* title)
{
    if (globalDesktop.windowCount >= GUI_MAX_WINDOWS)
    {
        // TODO: maybe make this 0 instead of -1
        return -1;
    }
    
    // TODO: eventually gonna have to find a free slot
    int windowIndex = globalDesktop.windowCount++;
    
    Window* window = &globalDesktop.windows[windowIndex];
    window->title = title;
    window->buffer.width = width;
    window->buffer.height = height;
    Rect windowRect = gui_get_window_rect(windowIndex);
    window->x = (globalDesktop.screen.width/2) - (windowRect.width/2);
    window->y = (globalDesktop.screen.height/2) - (windowRect.height/2);
    
    window->buffer.memory = kernel_alloc(window->buffer.width*window->buffer.height*4);
    globalDesktop.activeWindowId = windowIndex;
    
    return windowIndex;
}

static inline VideoBuffer* gui_get_window_buffer(unsigned int window)
{
    VideoBuffer* result = &globalDesktop.windows[window].buffer;
    return result;
}

static void gui_init_desktop(DesktopState* desktop, int width, int height)
{
    // screen
    desktop->screen.width = width;
    desktop->screen.height = height;
    desktop->screen.memory = kernel_alloc(width*height*4);
    desktop->activeWindowId = -1;
    
    // wallpaper
    desktop->wallpaper.width = width;
    desktop->wallpaper.height = height;
    desktop->wallpaper.memory = kernel_alloc(width*height*4);
    for (int y = 0; y < desktop->wallpaper.height; y++)
    {
        for (int x = 0; x < desktop->wallpaper.width; x++)
        {
            //unsigned int color = 0x00008672;
            //unsigned int color = 0x00257178;
            //unsigned int color = 0x000695D7;
            unsigned int color = 0x00036d9F;
            
            if ((((x/100) + (y/100)) % 2) == 0)
            {
                //color = 0x00007B6D;
                //color = 0x00013A50;
                //color = 0x004251AE;
                color = 0x002E3A80;
            }
            
            gfx_draw_pixel(&desktop->wallpaper, x, y, color);
        }
    }
    
    // cursor
    desktop->cursorIcon.width = CURSOR_ICON_WIDTH;
    desktop->cursorIcon.height = CURSOR_ICON_HEIGHT;
    desktop->cursorIcon.memory = (void*)CURSOR_ICON_DATA;
    desktop->cursorState = CURSOR_STATE_NONE;
    desktop->lastCursorX = globalMouseX;
    desktop->lastCursorY = globalMouseY;
}

static void gui_update_desktop(DesktopState* desktop)
{
    // update cursor
    switch (desktop->cursorState)
    {
        case CURSOR_STATE_NONE:
        {
            if (globalMouseState & 0x1)
            {
                for (int id = 0; id < desktop->windowCount; id++)
                {
                    Rect rect = gui_get_window_rect(id);
                    if (gui_is_point_in_rect(globalMouseX, globalMouseY, rect))
                    {
                        desktop->activeWindowId = id;
                    }
                    else
                    {
                        if (desktop->activeWindowId == id)
                        {
                            desktop->activeWindowId = -1;
                        }
                    }
                }
                
                if (desktop->activeWindowId != -1)
                {
                    Rect menuRect = gui_get_window_menu_rect(desktop->activeWindowId);
                    if (gui_is_point_in_rect(globalMouseX, globalMouseY, menuRect) ||
                        globalIsWindowKeyDown)
                    {
                        desktop->cursorState = CURSOR_STATE_DRAGGING;
                    }
                }
            }
            break;
        }
        
        case CURSOR_STATE_DRAGGING:
        {
            if (desktop->activeWindowId != -1)
            {
                Window* window = &desktop->windows[desktop->activeWindowId];
                int dx = globalMouseX - desktop->lastCursorX;
                int dy = globalMouseY - desktop->lastCursorY;
                window->x += dx;
                window->y += dy;
            }
            
            // if let go, stop
            if (!(globalMouseState & 0x1))
            {
                desktop->cursorState = CURSOR_STATE_NONE;
            }
            break;
        }
    }
    
    desktop->lastCursorX = globalMouseX;
    desktop->lastCursorY = globalMouseY;
}

static void gui_draw_desktop(DesktopState* desktop)
{
    // draw background
    gfx_blit_buffer(&desktop->screen, &desktop->wallpaper, 0, 0);
    
    // draw windows
    for (int id = 0; id < desktop->windowCount; id++)
    {
        if (desktop->activeWindowId != id)
        {
            gui_draw_window(&desktop->screen, id);
        }
    }
    gui_draw_window(&desktop->screen, desktop->activeWindowId);
    
    // draw cursor
    gfx_draw_image(&desktop->screen, &desktop->cursorIcon, globalMouseX, globalMouseY, 1);
}