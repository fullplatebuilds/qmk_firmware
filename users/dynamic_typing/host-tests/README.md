# Dynamic typing host tests

From the QMK repository root, run the native tests with Node.js 22+ and GCC:

```sh
node --test users/dynamic_typing/host-tests/run.mjs
```

This tests the QMK adapter, native prediction undo, and the K3 Quick Numbers
state machine without building or flashing a board or loading an emulator
checkout. It uses the generated prediction tables already in this repository.

To also check the generated tables, predictions, and ergonomic mappings against
the emulator, point `DYNAMIC_KEYBOARD_EMULATOR` at an emulator checkout with the
matching corpus CSVs and corrections:

```sh
DYNAMIC_KEYBOARD_EMULATOR=/path/to/dynamic-keyboard-emulator \
  node --test users/dynamic_typing/host-tests/run.mjs
```

The parity checks are skipped when the variable is unset.
