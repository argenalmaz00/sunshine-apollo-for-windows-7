# Windows touch input backends

Apollo accepts `touch_input_backend = auto|synthetic_pointer|mouse|virtual_hid|disabled`.
The default is `auto`. `virtual_hid_touch_device` defaults to
`\\.\ApolloVirtualTouch`.

- `synthetic_pointer` preserves native multi-touch and pen injection on Windows
  versions exposing the Synthetic Pointer API. The entry points are resolved
  with `GetProcAddress`; they are not mandatory PE imports.
- `mouse` maps the first contact (and pen) to absolute `SendInput` events over
  the complete virtual desktop. It supports Windows 7, one contact, no pressure,
  tilt, contact-area, or multitouch semantics.
- `virtual_hid` is a userspace client for a separately installed, signed virtual
  touchscreen driver. Apollo does not ship such a driver. The versioned packet
  contract is declared in `input_touch_hid_protocol.h`. If the device cannot be
  opened, `auto` falls back to `mouse`; an explicit selection disables touch.
- `disabled` ignores remote touch and pen input.

Every client connection owns its backend state. Destruction and disconnect call
`reset()`, which releases an emulated left mouse button or all HID contacts.
