// JavaScript side of client/platform/text_field.h and page_keys.h.

addToLibrary({
  $nanommoText: {
    fields: [],
    next: [],
    // Id of the edited field, its new text, and the id of
    // the field ended by Enter.
    editing: 0,
    changed: null,
    entered: 0,
    bar: null,

    start: () => {
      if (nanommoText.bar) {
        return;
      }
      const bar = document.getElementById('text-bar');
      const canvas = Module['canvas'];
      nanommoText.bar = bar;
      canvas.addEventListener(
        'touchend',
        (event) => {
          const touch = event.changedTouches[0];
          const rect = canvas.getBoundingClientRect();
          const x = touch.clientX - rect.left;
          const y = touch.clientY - rect.top;
          const field = nanommoText.fields.find(
            (f) => x >= f.x && x < f.x + f.width && y >= f.y && y < f.y + f.height,
          );
          if (field) {
            nanommoText.open(field);
          } else if (nanommoText.editing) {
            nanommoText.close();
          }
        },
        true,
      );
      bar.addEventListener('input', () => {
        nanommoText.changed = { id: nanommoText.editing, text: bar.value };
      });
      bar.addEventListener('keydown', (event) => {
        if (event.key === 'Enter') {
          event.preventDefault();
          nanommoText.changed = { id: nanommoText.editing, text: bar.value };
          nanommoText.entered = nanommoText.editing;
          nanommoText.close();
        }
      });
      bar.addEventListener('blur', () => {
        if (nanommoText.editing) {
          nanommoText.close();
        }
      });
    },

    open: (field) => {
      const bar = nanommoText.bar;
      bar.type = field.password ? 'password' : 'text';
      bar.placeholder = field.hint;
      bar.value = field.text;
      bar.hidden = false;
      nanommoText.editing = field.id;
      bar.focus();
      bar.setSelectionRange(bar.value.length, bar.value.length);
    },

    close: () => {
      nanommoText.editing = 0;
      nanommoText.bar.hidden = true;
      nanommoText.bar.blur();
    },
  },

  nanommo_text_fields_begin__deps: ['$nanommoText'],
  nanommo_text_fields_begin: () => {
    nanommoText.start();
    nanommoText.next = [];
  },

  nanommo_text_field__deps: ['$nanommoText', '$UTF8ToString'],
  nanommo_text_field: (id, x, y, width, height, password, hint, text) => {
    nanommoText.next.push({
      id,
      x,
      y,
      width,
      height,
      password: password !== 0,
      hint: UTF8ToString(hint),
      text: UTF8ToString(text),
    });
  },

  nanommo_text_fields_end__deps: ['$nanommoText'],
  nanommo_text_fields_end: () => {
    nanommoText.fields = nanommoText.next;
    const editing = nanommoText.editing;
    if (editing && !nanommoText.fields.some((f) => f.id === editing)) {
      nanommoText.close();
    }
  },

  nanommo_text_editing__deps: ['$nanommoText'],
  nanommo_text_editing: () => nanommoText.editing,

  nanommo_text_take__deps: ['$nanommoText', '$stringToUTF8'],
  nanommo_text_take: (text, size) => {
    const changed = nanommoText.changed;
    if (!changed) {
      return 0;
    }
    nanommoText.changed = null;
    stringToUTF8(changed.text, text, size);
    return changed.id;
  },

  nanommo_text_take_enter__deps: ['$nanommoText'],
  nanommo_text_take_enter: () => {
    const entered = nanommoText.entered;
    nanommoText.entered = 0;
    return entered;
  },

  $nanommoPage__postset: 'nanommoPage.start();',
  $nanommoPage: {
    start: () => {
      // GLFW hears a release on the canvas alone, and a drag can end outside
      // the window.
      const canvas = Module['canvas'];
      canvas.addEventListener('pointerdown', (event) => {
        if (event.pointerType === 'mouse') {
          canvas.setPointerCapture(event.pointerId);
        }
      });
      // A move to a screen of another density resizes the canvas, after GLFW has
      // set one pixel per point.
      const watchDensity = () => {
        matchMedia(`(resolution: ${devicePixelRatio}dppx)`).addEventListener(
          'change',
          () => {
            setTimeout(() => window.dispatchEvent(new Event('resize')));
            watchDensity();
          },
          { once: true },
        );
      };
      watchDensity();
      // Browsers hold the sound back until the player does something, and
      // miniaudio waits for a click.
      const wake = () => {
        const audio = window.miniaudio;
        if (audio && navigator.userActivation?.hasBeenActive !== false) {
          window.removeEventListener('keydown', wake, true);
          audio.unlock();
        }
      };
      window.addEventListener('keydown', wake, true);
    },
  },

  // Replaces GLFW's handlers of keydown, keyup, keypress and blur.
  $nanommoKeys__deps: ['$GLFW', '$nanommoPage'],
  $nanommoKeys__postset: 'nanommoKeys.start();',
  $nanommoKeys: {
    writing: false,
    pasted: null,
    // DOM key codes sent to GLFW, by event.code.
    down: new Map(),
    // By event.code, those no frame has seen yet, and those to release after
    // one has.
    pressed: new Set(),
    released: new Set(),

    start: () => {
      const keyPress = GLFW.onKeyPress;
      GLFW.onKeydown = nanommoKeys.press;
      GLFW.onKeyup = nanommoKeys.release;
      GLFW.onBlur = () => [...nanommoKeys.down.keys()].forEach(nanommoKeys.lift);
      GLFW.onKeyPress = (event) => {
        if (nanommoKeys.elsewhere(event)) {
          return;
        }
        keyPress(event);
        // Firefox searches the page on / and '.
        event.preventDefault();
      };
      window.addEventListener('paste', (event) => {
        if (nanommoKeys.writing && !nanommoKeys.elsewhere(event)) {
          nanommoKeys.pasted = event.clipboardData.getData('text/plain');
          event.preventDefault();
        }
      });
      // Safari sends paste to a page without an input after this alone.
      window.addEventListener('beforepaste', (event) => {
        if (nanommoKeys.writing && !nanommoKeys.elsewhere(event)) {
          event.preventDefault();
        }
      });
    },

    // The text bar of a touch screen edits its own text.
    elsewhere: (event) => event.target instanceof HTMLInputElement,

    // The place of a key for the game, as GLFW has it on a computer, and its
    // letter for the shortcuts of a text field.
    keyCode: (event) => {
      if (event.key === 'Meta') {
        return 0x5b;
      }
      const place = /^(?:Key|Digit)(.)$/.exec(event.code);
      return place && !nanommoKeys.writing ? place[1].charCodeAt(0) : event.keyCode;
    },

    press: (event) => {
      if (nanommoKeys.elsewhere(event)) {
        return;
      }
      const { writing, down, pressed, released } = nanommoKeys;
      const shortcut = event.ctrlKey || event.metaKey;
      const code = event.code || event.key;
      const letter = String.fromCharCode(event.keyCode);
      if (event.key !== 'Meta' && event.metaKey && !writing) {
        return;
      }
      // Its text comes with the paste event.
      if (writing && ((shortcut && letter === 'V') || (event.shiftKey && event.key === 'Insert'))) {
        return;
      }
      // Cmd+Left leaves the page, and Cmd+A selects it.
      if (
        event.key === 'Backspace' ||
        event.key === 'Tab' ||
        (writing && shortcut && ('AYZ'.includes(letter) || event.key.startsWith('Arrow')))
      ) {
        event.preventDefault();
      }
      if (!down.has(code)) {
        down.set(code, nanommoKeys.keyCode(event));
        pressed.add(code);
      }
      released.delete(code);
      // macOS sends no keyup for a key pressed with Cmd.
      if (event.metaKey && event.key !== 'Meta') {
        released.add(code);
      }
      GLFW.onKeyChanged(down.get(code), 1);
    },

    release: (event) => {
      nanommoKeys.letGo(event.code || event.key);
      if (event.key === 'Meta') {
        [...nanommoKeys.down.keys()]
          .filter((code) => !/^(Shift|Control|Alt|Meta)/.test(code))
          .forEach(nanommoKeys.letGo);
      }
    },

    // A press and a release between two frames would go unseen.
    letGo: (code) => {
      if (nanommoKeys.pressed.has(code)) {
        nanommoKeys.released.add(code);
      } else {
        nanommoKeys.lift(code);
      }
    },

    lift: (code) => {
      const { down, pressed, released } = nanommoKeys;
      const keyCode = down.get(code);
      pressed.delete(code);
      released.delete(code);
      if (down.delete(code)) {
        GLFW.onKeyChanged(keyCode, 0);
      }
    },
  },

  nanommo_apple_keyboard: () => /Mac|iPhone|iPad/.test(navigator.platform),

  nanommo_keys_frame__deps: ['$nanommoKeys'],
  nanommo_keys_frame: (writing) => {
    const { pressed, released } = nanommoKeys;
    nanommoKeys.writing = writing !== 0;
    [...released].filter((code) => !pressed.has(code)).forEach(nanommoKeys.lift);
    pressed.clear();
  },

  nanommo_take_pasted__deps: ['$nanommoKeys', '$stringToNewUTF8'],
  nanommo_take_pasted: () => {
    const text = nanommoKeys.pasted;
    nanommoKeys.pasted = null;
    return text ? stringToNewUTF8(text) : 0;
  },

  nanommo_copy__deps: ['$UTF8ToString'],
  nanommo_copy: (pointer) => {
    const text = UTF8ToString(pointer);
    // For http:// pages and frames without the permission.
    const byCommand = () => {
      const fill = (event) => {
        event.clipboardData.setData('text/plain', text);
        event.preventDefault();
      };
      document.addEventListener('copy', fill, true);
      document.execCommand('copy');
      document.removeEventListener('copy', fill, true);
    };
    if (navigator.clipboard) {
      navigator.clipboard.writeText(text).catch(byCommand);
    } else {
      byCommand();
    }
  },
});
