# Image component

The public API remains toolkit independent and is included by
`<compose/Compose.hpp>`. The original bytes overload is preserved.

## Load a local image

```cpp
#include <compose/Compose.hpp>
using namespace simpleutils::gui::compose;

void CompanyLogo(Composer& c) {
    c.ImageFile("assets/logo.png", 180, 90,
                Modifier().radius(12).padding(4));
}
```

Paths are resolved relative to the application's working directory unless an
absolute path is supplied. Supported formats depend on enabled wxWidgets image
handlers (normally PNG, JPEG, BMP and others). File decoding happens in the
GUI backend; missing or invalid sources display a placeholder rather than
opening an error dialog. A particular native image element caches the decoded
source, so switching its theme or changing another state does not reread the
same file. Give it a new key or a changed source to reload an edited file.

## Compose-style options

```cpp
ImageOptions image;
image.contentScale = ContentScale::Crop;
image.contentDescription = "Company logo";
image.placeholderText = "No logo";

c.Image(
    ImageSource::file("assets/logo.png"),
    image,
    Modifier().size(180, 120).radius(16)
);
```

`ImageSource::bytes(encoded)` accepts actual complete encoded binary image data
(e.g. PNG), preserving embedded NULs. It does not accept Base64 text directly.
The legacy overload continues to work:

```cpp
c.Image(encodedBytes, 180, 120, Modifier().padding(4));
```

| ContentScale | Behavior |
|---|---|
| Fit | Entire image visible, aspect ratio preserved (default) |
| Crop | Fills available area, aspect ratio preserved, extra clipped |
| FillBounds | Stretch to available area |
| Inside | Fit, never upscales |
| None | Original pixel dimensions, centered and clipped |

Set a fixed size with `Modifier().size(w, h)` or use dimensions in
`ImageOptions` as preferred content dimensions. If only one dimension is
specified, the other is inferred from the source aspect ratio. With no
dimensions, the image uses its natural aspect ratio with a preferred maximum
width of 512 pixels.

The content description is used for the native control name and tooltip.
Use an empty description for decorative images, and set
`showPlaceholder = false` to hide the failure label. There is no network
image loader or asynchronous decode in this component.

## Theme integration

```cpp
Theme theme = themes::Midnight();
theme.imageBackground = "#151d32";
theme.imagePlaceholderBackground = "#202b43";
theme.imagePlaceholderText = "#a4b3ce";
theme.imageBorderColor = "#364563";
theme.imageBorderWidth = 1;
theme.imageRadius = 16;

options.theme = theme;
```

All 17 themes support these tokens. Image background defaults to inherited
background; placeholder colors and border colors fall back to the theme's
surfaceAlt, mutedText and border. The original Bootstrap theme defaults to
a rectangular borderless frame, while the other presets use their shape and
border defaults. Modifier background, textColor (placeholder only), border,
radius and padding override the theme. Image pixels retain their original
colors and transparency. The gallery demonstrates Fit, Crop, and missing
image behavior using an embedded PNG, with no external assets required.

## Source files

- `include/compose/components/Image.h`
- `src/components/Image.cpp`
- `src/components/ImageLayout.h`
- `src/backends/wx/components/Image.h`
- `src/backends/wx/components/Image.cpp`

The umbrella header, Composer, Node and existing wx factory connect them.
The recursive CMake source discovery includes the implementation automatically.

`tests/ImageTests.cpp` tests the declarative API, binary preservation, all
scaling modes, preferred size calculation and theme-state invalidation without
opening native windows. The CMake target is `uiutilsImageTests`.
