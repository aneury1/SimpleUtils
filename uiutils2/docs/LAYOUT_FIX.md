# Full-height layout correction

The wx backend previously ignored `fillHeight` when adding children to a vertical wxBoxSizer. A root Row or Column using `Modifier().fill()` therefore received only its minimum height.

The backend now maps fillHeight to a vertical proportion of 1 unless an explicit positive weight is provided. Existing horizontal fillWidth behavior is unchanged. Fixed headers and footers without fillHeight or weight retain their intrinsic height. ChatDesk, WaveRoom and ShaderPlayground already use fill() and disable root scrolling, so no sample-specific sizing workaround is necessary.

For desktop layouts use `WindowOptions::scrollRoot = false`, a root `Modifier().fill()`, and explicit `Scroll` containers for scrollable content.

Manual regression: launch each sample, maximize, restore and resize. Check that the root fills the client area, the ChatDesk composer and WaveRoom player remain at the bottom, and the central content grows/shrinks and scrolls independently. Also verify ordinary scroll-root examples remain usable.

Validation: source inspection and archive integrity only; wxWidgets is not installed in the packaging environment.
