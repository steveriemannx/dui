## Window Attributes
| Attribute Name | Attribute Category | Default Value | Parameter Type | Function in [Window.h](../include/dui/Core/Window.h) | Purpose |
| :---              | :---    | :---    | :---   |:---                     |:--- |
| caption           | Title bar  | 0,0,0,0 | rect   | SetCaptionRect          |The margin of the draggable caption (title bar) area of the window; the last parameter is the distance from the top border, e.g. (0,0,0,36) |
| use_system_caption| Title bar  | false   | bool   | SetUseSystemCaption     |Sets whether to use the system title bar (defaults to true in `DUI_OS_POLLUXOS` builds, where the compositor owns the window decorations; the XML attribute always wins). When false on PolluxOS the self-drawn bar uses the PolluxDesk geometry and colors (see `docs/Build.md`) |
| snap_layout_menu  | Title bar  | true    | bool   | SetEnableSnapLayoutMenu |Whether to support showing the Snap Layouts menu (a Windows 11 feature: by hovering over the maximize button of a window or pressing Win + Z, you can easily access the Snap Layouts) |
| sys_menu          | Title bar  | true    | bool   | SetEnableSysMenu        |Whether the system window menu is shown when right-clicking the title bar (allows operations such as adjusting the window state and closing the window) |
| sys_menu_rect     | Title bar  | 0,0,0,0 | rect   | SetSysMenuRect          |The window menu area, at the top-left corner of the window title bar (double-clicking this area exits the window; clicking shows the system window menu); if not set in the XML, this feature is off by default |
| icon              | Title bar  |         | string | SetWindowIcon           |Sets the icon file path of the window; supports the ico format |
| text              | Title bar  |         | string | SetText                 |The window title string |
| textid            | Title bar  |         | string | SetTextId               |The ID of the window title string; the ID is specified in the multilingual file, e.g. (STRID_MIANWINDOW_TITLE) |
| show_caption_title | Title bar| false   | bool   | SetShowCaptionTitle      |Shows the standard window title in a self-drawn caption bar. The title text always comes from `Window text`; macOS centers the framework-injected title, while Windows uses the theme's `window_caption_title` Label. Off by default. System caption bars display the native window title. |
| caption_title_style | Title bar| | string | SetCaptionTitleStyle |Per-window style of the macOS framework-rendered caption title, a dui attribute list applied on top of the theme class "caption_title", e.g. caption_title_style="font='system_bold_16' text_align='left,vcenter'" |
| drag_drop         | Drag & drop    | true    | bool   | SetEnableDragDrop       |Sets whether drag-and-drop operations are allowed (dragging in files and dragging in text)<br>When drag_drop="true", the controls in this window support dragging in files and text<br>When drag_drop="false", the controls in this window do not support dragging in files and text |
| shadow_attached   | Window shadow| true    | bool   | SetShadowAttached       |Whether the window has a shadow effect attached, e.g. (true) |
| shadow_type       | Window shadow|         | string | SetShadowType           |Sets the shadow type of the window:<br> "default": default shadow <br> "big": shadow (big), square corners, with border (suitable for normal windows)<br> "big_round": shadow (big), rounded corners, with border (suitable for normal windows)<br> "small": shadow (small), square corners, with border (suitable for normal windows)<br> "small_round": shadow (small), rounded corners, with border (suitable for normal windows)<br> "menu": shadow (small), square corners, with border (suitable for pop-up windows, such as menus)<br> "menu_round": shadow (small), rounded corners, with border (suitable for pop-up windows, such as menus)<br> "none": no shadow, square corners, with border<br> "none_round": no shadow, rounded corners, with border |
| shadow_image      | Window shadow|         | string | SetShadowImage          |Use a custom shadow image to replace the default shadow effect; pay attention to the relative path and the nine-grid (corner) attributes when setting the path, e.g. (file='../public/shadow/shadow_big.svg' corner='64,64,68,70') |
| shadow_corner     | Window shadow| 0,0,0,0 | rect   | SetShadowCorner         |After setting the shadow_image attribute, set this attribute to specify the nine-grid (corner) description of the shadow material |
| shadow_border_round| Window shadow| 0,0       | size  | SetShadowBorderRound  |After setting the shadow_image attribute, set this attribute to specify the corner radius of the shadow |
| shadow_border_color| Window shadow|"#FFA3A3A3"|string | SetShadowBorderColor  |Sets the border color of the window shadow |
| shadow_border_size | Window shadow|2          |int    | SetShadowBorderSize   |Sets the border size of the window shadow; the actually displayed border size is half of this value |
| shadow_snap        | Window shadow| true      | bool  | SetEnableShadowSnap   |Sets whether the shadow supports window edge snapping; if true, when the window is close to the screen edge, the shadow on that side is automatically hidden to increase the effective space in the view |
| size              | Window size| 0,0     | size   | SetInitSize             |The initial size of the window; supported formats: size="1200,800", or size="50%,50%", or size="1200,50%", size="50%,800"; the percentages refer to the percentage of the screen width or height |
| size_contain_shadow| Window size| false  | size   |                         |Whether the initial size of the window (the size attribute) includes the window shadow; by default it does not; the actual size of the window is the configured size value + the shadow size |
| min_size          | Window size| 0,0     | size   | SetWindowMinimumSize    |The minimum size of the window, e.g. (320,240) |
| max_size          | Window size| 0,0     | size   | SetWindowMaximumSize    |The maximum size of the window, e.g. (1600,1200) |
| size_box          | Window size| 0,0,0,0 | rect   | SetSizeBox              |The margin of the window that can be dragged to change the window size, e.g. (4,4,6,6) |
| round_corner      | Window shape| 0,0     | size   | SetRoundCorner          |The corner radius of the window, e.g. (4,4) |
| alpha_fix_corner  | Window shape|14,14,14,14| rect | SetAlphaFixCorner       |The transparent channel repair range of the window's rounded corners |
| layered_window    | Window drawing| false   | bool   | SetLayeredWindow        |Sets whether it is a layered window |
| alpha             | Window drawing| 255     | int    | SetLayeredWindowAlpha   |Sets the transparency value [0, 255]; when alpha is 0, the window is completely transparent; when alpha is 255, the window is opaque.<br>Only valid when layered_window="true";<br>this parameter is used as an argument in the UpdateLayeredWindow function (BLENDFUNCTION.SourceConstantAlpha) |
| opacity           | Window drawing| 255     | int    | SetLayeredWindowOpacity |Sets the opacity value [0, 255]; when opacity is 0, the window is completely transparent; when opacity is 255, the window is opaque.<br>Only valid when IsLayeredWindow() is true; so if the current window is not a layered window, it is automatically set as a layered window internally <br>This parameter is used as an argument in the SetLayeredWindowAttributes function (bAlpha) |
| render_backend_type| Window drawing| "CPU"   | string |SetRenderBackendType     | "CPU": CPU drawing <br> "GL": OpenGL drawing <br> Notes: <br> (1) Within one thread, only one window is allowed to use OpenGL drawing; otherwise the program may crash <br> (2) Windows drawn with OpenGL cannot be layered windows (i.e. windows with the WS_EX_LAYERED attribute)<br> (3) For windows using OpenGL, each draw paints the entire window; partial drawing is not supported, so performance is not necessarily better than drawing with the CPU |

Note: for the parsing function of the window attributes, see: [WindowBuilder::ParseWindowAttributes function](../src/Core/WindowBuilder.cpp)    
Note: the tag name of the window in the XML is "Window"     
Usage example:    
```xml
<Window size="75%,90%" min_size="80,50" use_system_caption="false" caption="0,0,0,36"
        shadow_attached="true" layered_window="true" alpha="255" size_box="4,4,4,4">
</Window>
```

## Platform note (title bar / themes)

Theme trees are **self-contained per platform** and never fall back to each other:
`windows11`, `macos26` (and future per-platform roots) each carry the complete
layouts and resources for that platform; a missing resource is reported, not
silently resolved from `themes/default`. The `themes/default` tree is used by
platforms without a dedicated root and as a base for them only.

Platform differences follow three expression layers — do not add ad-hoc ways:

1. **Generic attributes** interpreted per platform backend: `use_system_caption`,
   `caption`, `shadow_type`, `render_backend_type`.
2. **Common caption-title attributes** for framework-rendered platform chrome:
   `show_caption_title`, `caption_title_style`.
3. **Platform chrome expressed in the platform's own theme file** (e.g. the
   Windows caption bar keeps its title Label + buttons; the macOS caption bar
   stays minimal because the framework injects traffic lights and the title).

Title-by-example: Windows draws the title as a `Label` inside the caption bar
(free layout/theme); macOS uses the same window-level request and injects a
centered title into the caption bar: `text="..."` + `show_caption_title="true"`
(+ optional `caption_title_style`).

## Fullscreen

`EnterFullscreen()` / `ExitFullscreen()` (bound to the green traffic light)
toggle the window fullscreen state; pressing ESC exits while the window is
fullscreen.

**macOS uses AppKit's native fullscreen transition by default**: the window gets
a dedicated Space, square display corners, the auto-hiding native title bar with
the real traffic lights, and the menu-bar reveal when the pointer reaches the top
edge. The self-drawn caption bar is hidden for the duration of the transition.
Native fullscreen needs a titled window (dui's normal chrome); a borderless
window such as `shadow_type="none"` falls back to covering the screen with its
own frame. Call `SetNativeFullscreenEnabled(false)` on the window to force that
legacy fallback (for example for kiosk-style apps that must not switch Spaces).
