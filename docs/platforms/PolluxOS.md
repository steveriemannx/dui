# PolluxOS integration profile

PolluxOS is a priority desktop integration and real-world validation target
for dui. It is a FreeBSD product profile, not a separate operating-system
backend. Follow the [platform integration rules](../PlatformIntegration.md).

## Current configuration

The native PolluxOS desktop uses `DUI_ENABLE_WAYLAND=ON` and
`DUI_OS_POLLUXOS=ON`. The product option defaults to `OFF` and requires
FreeBSD. The Wayland option alone must not select PolluxOS.

The product profile selects `themes/polluxos` and defaults to compositor-drawn
captions. `DUI_POLLUXOS_SELF_DRAWN_CAPTION` is an explicit product-only
alternative. The installed `Dui::App` target propagates enabled product
definitions. See [Build](../Build.md) for options and
[package generation](../../cmake/dui_install.cmake) for the export contract.

## Required division of work

- Maintain the official base theme and standard control states in dui. The
  desktop owns its design policy, composite application views and live settings.
- Reuse the Wayland backend for text composition, frame delivery, scaling and
  protocol negotiation. Keep product-specific extensions isolated and optional.
  Input dictionaries, candidate policy, output placement and session management
  belong to the desktop.
- Provide client-side decoration behavior and geometry. The compositor owns
  server-side drawing, window actions and focus. Verify a single caption and
  consistent content bounds across both decoration modes.
- The proposed PolluxKit system APIs and dui are peers. Neither may require
  the other's headers, targets, libraries or runtime initialization, even
  transitively. The PolluxOS profile must work without PolluxKit installed.
- Applications or private PolluxDesk helpers bind system state to dui controls.
  For example, dui exposes slider values and change events; the desktop reads
  and sets system volume. Do not introduce a separate PolluxUI framework.
- Do not link against PolluxDesk or the compositor, read private desktop
  configuration, call privileged helpers or require an OS checkout for tests.

## Verification for affected changes

| Configuration | Evidence |
| --- | --- |
| Plain FreeBSD, product option off | FreeBSD defaults retained; no product definitions or service requirements |
| PolluxOS, native Wayland | Correct theme, decoration ownership, focus, resize and keyboard input |
| Self-drawn caption enabled | No duplicate chrome; hit testing and content bounds agree |
| Installed PolluxOS SDK profile in a dui-only consumer | Public targets, definitions and resources work without PolluxKit, private desktop headers or source/build paths |
| Optional protocol absent | Documented fallback, no invalid protocol request or stuck frame |

For desktop-sensitive changes request a PolluxOS integration run at the same
revision. Record renderer, scale, input method and compositor version as
applicable. These checks are review expectations, not claims of CI coverage.
The downstream contract lives in the PolluxOS repository at
`docs/DuiIntegration.md`; no sibling checkout is required.
