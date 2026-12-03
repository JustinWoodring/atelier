/* Appended to the locally built Lua module. No JS bridge is available to Lua. */
const encoder = new TextEncoder(), decoder = new TextDecoder();
createRuneLua().then(lua => {
  if (!lua._rune_init()) throw new Error('Could not initialize Lua.');
  self.onmessage = ({ data: source }) => {
    const size = encoder.encodeInto(source, lua.HEAPU8.subarray(lua._rune_input(), lua._rune_input() + 8192));
    if (size.read !== source.length){ self.postMessage({ text: 'Code must fit in 8 KiB.', ok: false }); return; }
    const ok = !!lua._rune_run(size.written);
    const start = lua._rune_output();
    self.postMessage({ text: decoder.decode(lua.HEAPU8.subarray(start, start + lua._rune_output_size())), ok });
  };
  self.postMessage({ ready: true });
}).catch(error => { self.postMessage({ fatal: error.message }); });
