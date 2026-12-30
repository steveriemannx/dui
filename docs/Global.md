# Global (Global Styles)

The Global style provides a common style list, avoiding redundant code caused by repeating the same descriptions in multiple XML files and saving developers time spent on UI setup.

After calling the GlobalManager::Startup method, `global.xml` is looked up under
the configured resource path as the global style resource. Edit the source file
at [resources/themes/default/global.xml](../resources/themes/default/global.xml);
the runtime copy under `bin/resources/` is generated during configuration.
In the existing samples example code,
some preset global styles are included, such as fonts, colors and some common styles.

## 1. Default font names (DefaultFontFamilyNames)
```xml
<!-- Default font names, as a comma-separated list, matched in order until the first valid font is found and used as the default font name -->
<DefaultFontFamilyNames value="Microsoft YaHei,SimSun"/>
```
DefaultFontFamilyNames has only one attribute, value, which is used to set the default font list; different fonts are separated by commas (half-width characters).    
The setting above determines the default font name in the order of Microsoft YaHei and SimSun: if the Microsoft YaHei font exists, it is used as the default font; otherwise SimSun is used.

## 2. Fonts (Font)

If you want to add a font, add the following code to
[global.xml](../resources/themes/default/global.xml). After the program starts,
all fonts in the list are loaded into the cache, distinguished by their ID.

```xml
<!-- name is the font name, size is the font size, bold specifies whether the text is bold, underline specifies whether it contains an underline -->
<Font id="system_12" name="system" size="12" bold="true" underline="true"/>
```

The id attribute of the Font tag defines a font ID, which represents a set of font attributes: font name, font size, bold, italic, strikethrough and underline. When needed, simply specify the font ID. For example, if you want a Button to use the font with ID `system_12`, you can write:

```xml
<DefaultFontFamilyNames
    windows="Microsoft YaHei, SimSun"
    macos="PingFang SC"
    linux="Noto Sans CJK SC"
    freebsd="Noto Sans CJK SC"/>
```
When the UI is displayed, the dui UI library draws the button's text using the font attributes identified by the font ID "system_12" (font name: system default font; font size: 12; bold: yes; italic: yes).

### All available attributes of Font

| Attribute Name | Default Value | Parameter Type | Purpose |
| :--- | :--- | :--- | :--- |
| id | | string | Font ID |
| name | | string | The name of the font in the system: "system" means the system default font, "Microsoft YaHei" means Microsoft YaHei, and "SimSun" means SimSun |
| size | 12 | int | Font size, for example: 12 corresponds to the "small five" size, 14 to the "five" size, 16 to the "small four" size, 19 to the "four" size, 20 to the "small three" size, 21 to the "three" size |
| bold | false | bool | Whether bold |
| underline | false | bool | Whether underlined |
| strikeout | false | bool | Whether strikethrough |
| italic | false | bool | Whether italic |
| default | false | bool | Whether it is the default font; if no font is specified for a control, this font is used |

For the code that parses font attributes, see the `WindowBuilder::ParseFontXmlNode` function

## 3. Font files (FontFile)
The program can bundle its own font files, which are loaded at program startup and can be used without being installed as system fonts.    
Generally, defining a complete font requires 4 font files: a regular font file, a bold file, an italic file and a bold-italic file.    
For example, to add font files for a font named `Roboto Mono`, add the following code to global.xml:
```xml
<!-- Font files (placed in the fonts directory under the resource root); loaded at program startup; after loading they can be used in the same way as system fonts -->
<FontFile file="RobotoMono-Regular.ttf" desc="Font name: Roboto Mono, regular"/>
<FontFile file="RobotoMono-Bold.ttf" desc="Font name: Roboto Mono, bold"/>
<FontFile file="RobotoMono-Italic.ttf" desc="Font name: Roboto Mono, italic"/>
<FontFile file="RobotoMono-BoldItalic.ttf" desc="Font name: Roboto Mono, bold italic"/>
```
Place the four font files `RobotoMono-Regular.ttf`, `RobotoMono-Bold.ttf`, `RobotoMono-Italic.ttf` and `RobotoMono-BoldItalic.ttf` in the fonts directory of the resource root (bin\resources\fonts). After the program starts, these font files are loaded.    
Once the font files are loaded, the `Roboto Mono` font can be used in the same way as fonts like Microsoft YaHei and SimSun; see the usage described in `2. Fonts (Font)` in this document.

### All available attributes of FontFile

| Attribute Name | Default Value | Parameter Type | Purpose |
| :--- | :--- | :--- | :--- |
| file |      | string | File name of the font file; the font file must be placed in the fonts directory of the resource root|
| desc |      | string | Description of the font file; it has no other purpose|

After the font files are configured, they are used exactly like system fonts (i.e., the font can be specified via the Font tag).

### Example usage of FontFile
In the preceding section, the FontFile tag was used to define a font named `Roboto Mono`. To use it, first define a font ID:
```xml
<!-- name is the font name, size is the font size, bold specifies whether the text is bold, italic specifies whether it is italic -->
<Font id="roboto_mono_12" name="Roboto Mono" size="12" bold="true" italic="true"/>
```
Then use that font ID (`roboto_mono_12`) to set the font attributes of the text in a control.    
For example, to define a button with this font ID, the XML configuration can be written as follows:
```xml
<Button text="Hello Button" font="example_font_12"/>
```
Note: the Roboto Mono font can only be used to display English letters; it does not support Chinese, so do not use this font to display Chinese text.    

## 4. Colors (TextColor)

You can add commonly used colors to `global.xml` as shown below:

```xml
<!-- name is the color name, value is the color value -->
<TextColor name="default_font_color" value="#ff333333"/>
```

Then, when you need to use this color to set the text color of a Label, you can write:

```xml
<Label text="Hello Label" normal_text_color="default_font_color"/>
```

### All available attributes of TextColor

| Attribute Name | Default Value | Parameter Type | Purpose |
| :--- | :--- | :--- | :--- |
| name | | string | Color name |
| value | | string | Color value|

A valid color value is defined as follows:
1. In the form "#FFFFFFFF": starts with "#" and consists of 8 hexadecimal characters, an ARGB-format color value (from left to right: the 1st and 2nd characters represent A (alpha), the 3rd and 4th represent R (red), the 5th and 6th represent G (green), and the 7th and 8th represent B (blue));
2. In the form "#FFFFFF": starts with "#" and consists of 6 hexadecimal characters, an RGB-format color value (from left to right: the 1st and 2nd characters represent R (red), the 3rd and 4th represent G (green), and the 5th and 6th represent B (blue)). Colors in this format contain no alpha channel and are treated as opaque;
3. Directly specify a predefined color alias: for example, "Blue" means blue, "Aqua" means light green, etc. These color aliases are defined in [src/Core/UiColors.cpp](../src/Core/UiColors.cpp), and the color values are defined in [include/dui/Core/UiColors.h](../include/dui/Core/UiColors.h). These color aliases can be used directly without defining colors in `global.xml`.    
For example, all of the following XML configurations are valid:
```xml
<Button text="Hello Button" font="my_font_12"/>
```

| Attribute | Default | Type | Example | Description |
| :--- | :--- | :--- | :--- | :--- |
| file | | string | `MyFont-Regular.ttf` | Font file name; resolved under the resource root's `fonts` directory by default; `fonts/MyFont-Regular.ttf` also works |
| desc | | string | `MyFont, regular` | Description only |

Notes:

- `file` is first looked up under `<resource root>/fonts`, then under the resource root;
- `name` must match the internal font name exactly, including spaces and case, otherwise the font cannot be used;
- The font must contain the characters used by the UI (Simplified Chinese and English). Latin-only fonts (such as monospaced Roboto Mono) must not be used for Chinese, otherwise characters fall back or render incorrectly; RobotoMono under `bin/resources/fonts` is a reference;
- Fonts can also be loaded in code: `GlobalManager::Instance().Font().AddFontFile(fileName, desc)`;
- For multilingual UIs, verify after switching languages that font size, line height, and wrapping still fit the layout.

## 4. Colors (ThemeColor / TextColor)

### 4.1 Definition and usage

```xml
<ThemeColor name="text_default" value="#FFE5E7EB" type="text" category="text_color"
            fixed="false" comment_cn="Primary text/light gray white" comment_en="Primary text/light gray white"/>
```

```xml
<Label text="Hello Label" normal_text_color="text_default"/>
```

`ThemeColor` and `TextColor` are parsed identically; use `ThemeColor` in new code.

| Attribute | Default | Type | Example | Description |
| :--- | :--- | :--- | :--- | :--- |
| name | | string | `text_default` | Color name referenced by control attributes |
| value | | string | `#FFE5E7EB` | Color value; formats in §4.2 |
| type | | string | `text` | Functional type: `common`, `text`, `window`, `button`, `menu_bar`, `list_ctrl`, etc. (used by theme generation tools; ignored at runtime) |
| category | | string | `text_color` | Category: `basic_color`, `text_color`, `border_color`, `bg_color`, etc. (used by theme generation tools; ignored at runtime) |
| fixed | false | bool | `true` | When `true`, the value is fixed and the theme generator will not regenerate it (ignored at runtime) |
| comment_cn | | string | `Primary text` | Chinese comment (for tools and docs) |
| comment_en | | string | `Primary text` | English comment (for tools and docs) |

> Runtime parsing reads only `name` and `value`; `type`, `category`, `fixed`, `comment_cn`, and `comment_en` are used by `ThemeGenerator` and `docs/Tools`.

### 4.2 Valid color values

1. `#AARRGGBB`: 8 hex digits, ARGB;
2. `#RRGGBB`: 6 hex digits, RGB, treated as opaque;
3. Predefined color names: `Blue`, `Aqua`, etc.; names and values are defined in [UiColors.cpp](../src/Core/UiColors.cpp) and [UiColors.h](../include/dui/Core/UiColors.h);
4. `0xAARRGGBB` / `0xRRGGBB` also work.

```xml
<Label text="Hello Label" normal_text_color="Aqua"/>
<Label text="Hello Label" normal_text_color="0xFF00FFFF"/>
<Label text="Hello Label" normal_text_color="0x00FFFF"/>
```

## 5. Images (including animated images)

### All available attributes of images

| Attribute Name | Default Value | Parameter Type | Purpose |
| :--- | :--- | :--- | :--- |
| file | | string | File name of the image resource (with path); the image resource is loaded according to this setting, for example: <br>(1) `file="render/svg_test.png"`: specifies the image resource with a relative path; the render directory should be in the program's resource directory `resources/themes/default`<br>(2) `file="svg_test.png"`: no path is specified; when the file is in the same directory as the XML file, no path needs to be specified <br>(3) `file="public/button/window-minimize.svg"`: the relative directory approach; the public directory is the common resource directory, which contains many subdirectories storing common image resources by category; this directory is in the program's resource directory `resources/themes/default`<br>(4) `file="D:/image/apng_test.png"`: specifies the image resource with an absolute path|
| name | | string | Name of the image resource (a unique string within the control, used to identify the image resource)<br>Once set, the interface of the image resource can be obtained via the `Image* Control::FindImageByName(const DString& imageName) const` function|
| width | | string | Image width; the image can be enlarged or shrunk: the value can be pixels or a percentage, for example:<br> width="300": sets the image width to 300 pixels<br>width="75%": sets the image width to 75% of the original image width <br>If only the width is set and not the height, the image height is scaled proportionally to the width|
| height | | string | Image height; the image can be enlarged or shrunk: the value can be pixels or a percentage, for example:<br> height="300": sets the image height to 300 pixels<br>height="75%": sets the image height to 75% of the original image height <br>If only the height is set and not the width, the image width is scaled proportionally to the height| 
| src | | rect | Sets the source region of the image, in the format src="left,top,right,bottom": it can be used to include only part of the source image (for example, with this mechanism, the state images of a button can be combined into one large image, and the image resource of each state can then be specified via src)<br>The region specified by src is based on the rectangle (0,0,image width,image height) of the source image<br>If width and height are used to specify the width and height attributes of the image, the src region is based on the rectangle (0,0,width,height) of the specified size<br>For example: if the source image is 100 wide and 100 high, specifying `src="10,5,60,40"` means taking the image content with origin at "10,5", width 60 and height 40 as the image resource |
| corner | | rect | The nine-patch drawing attribute of the image. Example usage: corner="left,top,right,bottom". Image diagram:<br> <img src="./Images/nine-patch.png"/> <br>When drawing an image with the nine-patch method, the image is divided into nine regions:<br>The four corners (regions: 1, 3, 7, 8) are not stretched when drawn <br>The four edges (regions: 2, 4, 6, 9) are stretched when drawn<br>The middle region (5) is stretched by default when drawn; alternatively, the xtiled="true" and ytiled="true" attributes can be set to choose tiled drawing <br>The parameters specified by the corner attribute set the width or height of the regions (4, 2, 6, 9) <br>The region specified by corner is based on the rectangle (0,0,image width,image height) of the source image<br>If width and height are used to specify the width and height attributes of the image, the corner region is based on the rectangle (0,0,width,height) of the specified size<br>For example: corner="4,2,6,9" means region 4 has a width of 4 pixels, region 2 a height of 2 pixels, region 6 a width of 6 pixels and region 9 a height of 9 pixels |
| dest | | rect | Sets the target region where the image is drawn; this region is a rectangle relative to the top-left corner of the owning control (Control::GetRect())<br>For example (assume the control's rectangle is 100 wide and 100 high):<br>(1) dest="10,20,60,70": within the control's rectangle, the image is displayed at the position (10,20) relative to the control's top-left corner, with a width and height of 50 pixels<br>(2) dest="10,20": within the control's rectangle, the image is displayed at the position (10,20) relative to the control's top-left corner, with the width and height of the image resource (only the top-left coordinates may be set; in that case the drawing target rectangle is the same size as the image resource) |
| dest_scale |true | bool | Only valid when the dest attribute is set; controls whether the dest attribute is scaled according to DPI<br>For example (assume the current screen DPI scale is 200%):<br>(1) dest="10,20,60,70" dest_scale="true": when drawing, the dest region scaled by DPI becomes: dest="20,40,120,140" <br>(2) dest="10,20,60,70" dest_scale="false": when drawing, DPI scaling is disabled and the actual region remains: dest="10,20,60,70" <br> If not set, the default value of dest_scale is true<br>The value of this option generally does not need to be specified; keeping the default adapts to screens with various DPI settings|
| dpi_scale |true | bool | Whether the image supports screen DPI adaptation: <br> (1) dpi_scale="true": DPI adaptation is supported; the displayed size of the image is scaled proportionally by the screen DPI scale <br>(2) dpi_scale="false": DPI adaptation is not supported; the displayed size of the image stays at the original size and does not change with DPI <br>If dpi_scale="false" is set, when the screen DPI changes, the displayed size of the image will not change with the DPI, and the layout will look different at different DPIs<br>In addition to affecting the displayed region size after the image is loaded, this option also affects the DPI adaptation of the image's width, height, src and corner attribute values<br>If the dpi_scale option is not set, the default value is true. This option generally does not need to be adjusted; keeping the default makes the UI layout adapt to various screen DPIs|
| adaptive_dest_rect | false | bool | Automatically fits the image size to the target region (scales the image proportionally); halign/valign can be used to set the alignment of the image within the target region <br> Usage: adaptive_dest_rect="true" or adaptive_dest_rect="false"|
| margin | | rect | Sets the margin of the image within the target region |
| halign | | string | Horizontal alignment; possible values: "left", "center", "right" |
| valign | | string | Vertical alignment; possible values: "top", "center", "bottom" |
| fade | 255 | int | Opacity of the image; valid range: 0 - 255 |
| xtiled | false | bool | Tiles the image horizontally; usage: xtiled="true" or xtiled="false"  |
| full_xtiled | false | bool | When tiling horizontally, ensures the whole image is drawn; only valid when xtiled is true |
| ytiled | false| bool | Tiles the image vertically; usage: ytiled="true" or ytiled="false" |
| full_ytiled | false | bool | When tiling vertically, ensures the whole image is drawn; only valid when ytiled is true |
| tiled_margin | 0 | int | The spacing between tiled images when tiling; sets tiled_margin_x and tiled_margin_y to the same value |
| tiled_margin_x | 0 | int | The spacing between tiled images when tiling; this value is the horizontal tiling spacing and is only valid when xtiled is true |
| tiled_margin_y | 0 | int | The spacing between tiled images when tiling; this value is the vertical tiling spacing and is only valid when ytiled is true |
| tiled_padding |  | UiPadding | The padding within the target region when tiling (combined with TiledMargin, this padding can form a grid); only valid when xtiled is true or ytiled is true|
| window_shadow_mode | false | bool | When drawing with the nine-patch method, the middle part is not drawn (for example, for window shadows only the border needs to be drawn, not the middle part, to avoid unnecessary drawing) |
| icon_size | 32 | int | If it is an ICO file, specifies the image size for loading the ICO file |
| icon_as_animation | false | bool | If it is an ICO file, specifies whether to load it as a multi-frame image (displayed as an animated image) |
| icon_frame_delay | 1000 | int | If it is an ICO file, when displayed as a multi-frame image, the playback interval of each frame, in milliseconds |
| auto_play | true | bool | If it is an animated image, whether to play automatically; usage: auto_play="true" or auto_play="false" |
| async_load | true | bool | Whether the image supports asynchronous loading (i.e., loading the image data on a child thread to avoid freezing the main UI),<br> usage: async_load="true" or async_load="false"  <br>The default value can be changed via the GlobalManager::Instance().Image().SetImageAsyncLoad function |
| play_count | -1 | int | If it is an animated image, sets the number of times it plays. The meaning of the values: <br> -1: plays indefinitely <br> 0 : no valid play count; uses the image's default value (if the animated image has no such feature, it plays indefinitely) <br> >0: a specific play count; playback stops after the count is reached |
| pag_max_frame_rate | 30 | int | If it is a PAG file, specifies the frame rate of the animation |
| assert | true | bool | Whether to allow asserting when the image fails to load (when compiled in debug mode); usage: assert="true" or assert="false"|

Examples of using images:
```xml
<!-- Use the file name: the image file is in the same directory as the XML file; no directory needs to be specified -->
<Control bkimage="logo_18x18.png"/>
```

| Attribute | Default | Type | Example | Description |
| :--- | :--- | :--- | :--- | :--- |
| name | | string | `SIZE_TITLEBAR_HEIGHT` | Variable name; case-sensitive |
| value | | string | `36` | Variable value; referenced as `${name}` |

### 5.2 Expansion rules

- Expansion happens **while parsing**: `ThemeColor`, `FontFile`, `DefaultFontFamilyNames`, `FallbackFontFamilyNames`, etc. are expanded before registration;
- Those settings must follow the `Var` they reference; `Class` attributes are expanded twice (at parse time and at apply time), so ordering is more forgiving, but defining variables first is still recommended;
- Nested references (a value referencing another variable) are supported, up to 100 expansions; self or circular references (e.g. `A=${A}`) stop after the limit and remain unchanged instead of looping forever;
- Values are not expanded at definition time, only at use time;
- Variables apply only within `Global` resources and are not injected into control attributes; an unmatched `${}` is left as-is.

## 6. Images (Static, Animated, SVG)

Images are configured with inline attributes, e.g. `bkimage="file='...' width='24'"`. Use double quotes outside and single quotes (or braces `{}`) inside to avoid escaping.

### 6.1 Basic attributes

| Attribute | Default | Type | Example | Description |
| :--- | :--- | :--- | :--- | :--- |
| file | | string | `file='public/button/window-minimize.svg'` | Image path: relative to the XML file, relative to the resource root (e.g. `public/...`), or absolute |
| name | | string | `name='logo'` | Unique image name inside the control; retrievable with `Control::FindImageByName` |
| width | | string | `width='24'` / `width='75%'` | Display width (pixels or percentage); height scales proportionally if omitted |
| height | | string | `height='24'` | Display height; width scales proportionally if omitted |
| src | | rect | `src='10,5,60,40'` | Source sub-rectangle (left,top,right,bottom) for state images packed into one file |
| corner | | rect | `corner='4,2,6,9'` | Nine-patch stretch margins (left, top, right, bottom); values are independent |
| dest | | rect | `dest='10,20,60,70'` | Destination rectangle relative to the control's top-left; two values mean the top-left point only |
| dest_scale | true | bool | `dest_scale='false'` | Whether `dest` is scaled by DPI |
| dpi_scale | true | bool | `dpi_scale='false'` | Whether the image scales with screen DPI; also affects `width`/`height`/`src`/`corner` DPI handling |
| adaptive_dest_rect | false | bool | `adaptive_dest_rect='true'` | Scales the image proportionally to fit the destination, aligned by `halign`/`valign` |
| margin | | rect | `margin='2,0,2,0'` | Image margin inside the destination area |
| halign | | string | `halign='center'` | Horizontal alignment: `left`, `center`, `right` |
| valign | | string | `valign='center'` | Vertical alignment: `top`, `center`, `bottom` |
| fade | 255 | int | `fade='80'` | Opacity, 0 - 255 |

Nine-patch (`corner`): corners are not stretched, edges stretch along one axis, and the center is stretched by default (or tiled). `src` and `corner` are relative to the source image; if `width`/`height` are set, they are relative to the scaled size.

### 6.2 Tiling

| Attribute | Default | Type | Example | Description |
| :--- | :--- | :--- | :--- | :--- |
| xtiled | false | bool | `xtiled='true'` | Tile horizontally |
| full_xtiled | false | bool | `full_xtiled='true'` | Keep the whole image when tiling horizontally; only with `xtiled='true'` |
| ytiled | false | bool | `ytiled='true'` | Tile vertically |
| full_ytiled | false | bool | `full_ytiled='true'` | Keep the whole image when tiling vertically; only with `ytiled='true'` |
| tiled_margin | 0 | int | `tiled_margin='4'` | Gap between tiles; sets both x and y |
| tiled_margin_x | 0 | int | `tiled_margin_x='4'` | Horizontal tile gap |
| tiled_margin_y | 0 | int | `tiled_margin_y='4'` | Vertical tile gap |
| tiled_padding | | UiPadding | `tiled_padding='2,2,2,2'` | Padding inside the destination when tiling; forms a grid with `tiled_margin` |
| window_shadow_mode | false | bool | `window_shadow_mode='true'` | Skip the center in nine-patch drawing (window shadows need only the border) |

### 6.3 Animated images and ICO

| Attribute | Default | Type | Example | Description |
| :--- | :--- | :--- | :--- | :--- |
| auto_play | true | bool | `auto_play='false'` | Whether an animated image plays automatically |
| play_count | -1 | int | `play_count='3'` | Play count: `-1` loops forever, `0` uses the image default, `>0` stops after that many plays |
| pag_max_frame_rate | 30 | int | `pag_max_frame_rate='24'` | Animation frame rate for PAG files |
| icon_size | 32 | int | `icon_size='48'` | Image size selected when loading ICO files |
| icon_as_animation | false | bool | `icon_as_animation='true'` | Load ICO as multi-frame animation; when off, a multi-entry ICO loads the single best match for `icon_size` |
| icon_frame_delay | 1000 | int | `icon_frame_delay='100'` | Frame interval (ms) for multi-frame ICO |
| async_load | true | bool | `async_load='false'` | Load/decode asynchronously on the image decode thread to avoid UI stalls |

`async_load` details:

- The default can be changed with `GlobalManager::Instance().Image().SetImageAsyncLoad()`;
- Decode thread count is set by `GlobalManager::Instance().SetImageDecodeThreadCount()` (auto-computed from CPU cores, range 2~4);
- Multi-frame images use a pre-decode window that keeps only a few frames ahead of the play position.

### 6.4 SVG color replacement

`svg_replace_colors` lets one SVG serve multiple theme colors instead of one file per color.

| Attribute | Default | Type | Example | Description |
| :--- | :--- | :--- | :--- | :--- |
| svg_replace_colors | | string | `#B5B5B5\|color_gray_light` | Replaces color A with color B; separate groups with semicolons |
| assert | true | bool | `assert='false'` | Whether a failed image load asserts in Debug builds |

- Format is `original|target`, multiple groups separated by `;`, e.g. `#B5B5B5|color_gray_light;#B2B2B2|color_gray_dark`;
- The target may be a color name defined in `global.xml` or a color value; if it is not a color, a plain string replacement is performed;
- The repository defines common mappings as variables (`SVG_COLOR_BORDER`, `SVG_COLOR_INACTIVE`, `SVG_COLOR_DISABLED`, `SVG_COLOR_ACCENT`, `SVG_COLOR_DARK`), used as `svg_replace_colors='${SVG_COLOR_BORDER}'`.

### 6.5 Examples

```xml
<!-- Use a relative directory + file name: the image file is not in the same directory as the XML file,
     specify the relative directory of the file (relative to the directory of the XML file) -->
<Control bkimage="public/animation/loading1.json"/>

<!-- Inline attributes + nine-patch -->
<Control bkimage="file='public/input/bg.png' corner='4,4,4,4'"/>

<!-- Animated image -->
<Control width="auto" height="auto"
         bkimage="file='gif_test.gif' width='150' play_count='-1'"
         valign="center" margin="8"/>
```

```xml
<!-- Use image attributes: the normal_image attribute specifies an image and sets its attributes 
     attribute values can be enclosed in single quotes "'" (e.g. width='24') -->
<Class name="btn_wnd_min_11" 
       normal_image="file='public/button/window-minimize.svg' width='24' height='24' valign='center' halign='center'" 
       hot_color="AliceBlue" 
       pushed_color="Lavender"/>
```

## 7. Common Styles (Class)

### 7.1 Basic usage

```xml
<!-- The following code demonstrates how to use animated images -->
<HBox width="auto" height="auto">           
    <Control width="auto" height="auto" bkimage="file='gif_test.gif' width='150' playcount='-1'" valign="center" margin="8"/>            
    <Control width="auto" height="auto" bkimage="file='apng_test.png' width='150' playcount='-1'" valign="center" margin="8"/>
    <Control width="auto" height="auto" bkimage="file='webp_test.webp' width='150' playcount='-1'" valign="center" margin="8"/>
</HBox>
```

```xml
<!-- The following code demonstrates how to use the Event to control animated images (render example) -->
<Control width="80" height="80" bkimage="file='fan.gif' width='80' height='80' playcount='0' valign='center' halign='center'" hot_color="AliceBlue" pushed_color="Lavender">
    <Event type="mouse_enter" receiver="" apply_attribute="start_image_animation={}" />
    <Event type="mouse_leave" receiver="" apply_attribute="stop_image_animation={}" />
</Control>
```

## 6. Common styles (Class)

Common styles allow us to preset collections of frequently used styles, for example a title bar with a height of 34, an automatically stretched width and caption.png as its background.
Or a common style button with a width of 80 and a height of 30, and so on. All of these can be solved with common styles. The following example demonstrates a common style button:

```xml
<!-- name is the name of the common style; the rest are the attributes of that common style -->
<Class name="btn_global_blue_80x30" font="system_14" normal_text_color="white" 
       normal_image="file='public/button/btn_global_blue_80x30_normal.svg'" 
       hot_image="file='public/button/btn_global_blue_80x30_hovered.svg'" 
       pushed_image="file='public/button/btn_global_blue_80x30_pushed.svg'" 
       disabled_image="file='public/button/btn_global_blue_80x30_normal.svg' 
       fade='80'"/>
```

The code above defines a button common style named `btn_global_blue_80x30`, using the font ID system_14, with the font color `white` in the normal state,
and sets different background images for the normal, hot and pushed states respectively, and finally enables a fade effect. When we need to apply this common style to a button, we can write:

```xml
<Class name="btn_window_settings" ... control_name="btn_window_settings"/>
```

Note that **the `class` attribute must be the first attribute**. When you need to override an attribute specified in a common style, simply redefine that attribute after the `class` attribute. For example, if you want your button not to use the font style of the common style, you can write:

```xml
<!-- Indicator-style TabCtrl -->
<TabCtrl class="tab_ctrl tab_ctrl_indicator"/>

<!-- Indicator-style tab item -->
<TabCtrlItem class="tab_ctrl_item tab_ctrl_item_indicator"/>

<!-- Rounded + collapsible group box -->
<GroupBox class="group_box_round group_box_collapsible"/>
```

When defining a common style, if an attribute value is enclosed in double quotes, double quotes cannot be used inside it (if you must, you can use the XML escape character for double quotes). In such cases, you can use single quotes or curly braces to improve readability. For example, the following defines a common style for a drop-down combo box, in which single quotes (padding='1,1,1,1') and curly braces (padding={1,0,0,0}) are used.
```xml
<!-- Combo box -->
<Class name="combo" bkcolor="white" padding="1,1,1,1" border_size="1" border_color="light_gray" hot_border_color="blue" 
                    combo_tree_view_class="padding='0,0,0,0' border_size='0,0,0,0' bkcolor='white' border_color='gray' indent='20' class='tree_view'"
                    combo_tree_node_class="tree_node" 
                    combo_icon_class="bkimage='public/caption/logo.svg' width='auto' height='auto' valign='center' margin='2,0,2,0'" 
                    combo_edit_class="bkcolor='white' text_align='vcenter' text_padding='2,0,2,0' single_line='true' word_wrap='false' auto_hscroll='true'"
                    combo_button_class="height={stretch} width={auto} margin={1,0,0,0} padding={1,0,0,0} border_size={1,0,0,0} hot_border_color={blue} pushed_border_color={blue} valign={center} hot_color={#FFE5F3FF} pushed_color={#FFCCE8FF} normal_image={file='public/combo/arrow_normal.svg' valign='center'} hot_image={file='public/combo/arrow_hot.svg' valign='center'}"/>
```

### All available attributes of Class

| Attribute Name | Default Value | Parameter Type | Purpose |
| :--- | :--- | :--- | :--- |
| name | | string | Name of the common style |
| Any custom name | | string | The value of the common style; it must be XML-escaped or use single quotes ('') or curly braces ({}) instead of double quotes |

## 7. Interfaces related to global resource management

| Class Name | Associated Header File| Purpose |
| :--- | :--- | :--- |
| GlobalManager | [include/dui/Core/GlobalManager.h](../include/dui/Core/GlobalManager.h) | Global attribute management utility class, used to manage various global attributes, including global styles (global.xml) and language settings |
| IRenderFactory | [include/dui/Render/IRender.h](../include/dui/Render/IRender.h) | Management class of the rendering interface, used to create rendering implementation objects such as Font, Pen, Brush, Path, Matrix, Bitmap and Render |
| FontManager | [include/dui/Core/FontManager.h](../include/dui/Core/FontManager.h) | Management class of fonts |
| ColorManager | [include/dui/Core/ColorManager.h](../include/dui/Core/ColorManager.h) | Management class of colors |
| IconManager | [include/dui/Core/IconManager.h](../include/dui/Core/IconManager.h) | HICON handle manager |
| MemoryResourceManager | [include/dui/Core/MemoryResourceManager.h](../include/dui/Core/MemoryResourceManager.h) | Custom embedded binary resource manager |
| DpiManager | [include/dui/Core/DpiManager.h](../include/dui/Core/DpiManager.h) | DPI manager, used to support features such as DPI adaptation |
| TimerManager | [include/dui/Core/TimerManager.h](../include/dui/Core/TimerManager.h) | Timer manager |
| LangManager | [include/dui/Core/LangManager.h](../include/dui/Core/LangManager.h) | Multi-language support manager |
| ImageManager | [include/dui/Core/ImageManager.h](../include/dui/Core/ImageManager.h) | Management class of images |
| ImageDecoderFactory | [include/dui/Image/ImageDecoderFactory.h](../include/dui/Image/ImageDecoderFactory.h) | Management class of image decoders, supporting extensible image formats |
| ThreadManager | [include/dui/Core/ThreadManager.h](../include/dui/Core/ThreadManager.h) | Thread manager, used to support inter-thread communication |
| CursorManager | [include/dui/Core/CursorManager.h](../include/dui/Core/CursorManager.h) | Cursor management class |
| WindowManager | [include/dui/Core/WindowManager.h](../include/dui/Core/WindowManager.h) | Window management class |

## 8. Resources added with the upstream update

* **Font families**: besides the existing `system_*` sizes, every theme now defines the 13px and
  15px families (`system_13`, `system_15`, and their `bold`, `underline`, `italic`, `strikeout`
  and `fullstyle` variants), used by the controls ported from upstream.
* **Semantic color palette**: every theme defines the semantic colors used by the new controls
  (`bg_window_main`, `bg_window_card`, `bg_titlebar`, `text_default`, `text_muted`,
  `text_disabled`, `text_badge`, `color_accent`, `bg_overlay`, `bg_progress`,
  `bg_progress_track`, `bg_switch_track_off`, `bg_switch_track_on`, `bg_switch_thumb_off`,
  `bg_richedit`, `border_window`, `border_richedit_normal`, `border_focus_ring`, ...). A control
  that takes a semantic color name falls back gracefully when a theme does not define it, but
  the shipped themes define the whole set.
* **Control style classes**: `switch`/`switch_ios`/`switch_fluent`/`switch_material`,
  `badge`/`badge_dot`, `mask`, `range_slider_horizontal`/`range_slider_vertical`,
  `stepper_node`, `search_box*`, `tag_input*`, `auto_complete*`, `list_ctrl_combo_*`,
  `list_ctrl_datetime`, `flyout*`, `calendar*` and `tab_ctrl_item_badge*`, all defined in each
  theme's `global.xml`.
* **`Include` nodes in `global.xml`**: a global XML file may reference another XML file in the
  same directory whose root node is `<Global>`, registering the fonts, colors, classes and
  further includes declared there:

```xml
<Global>
    <Include src="global_controls.xml"/>
</Global>
```
