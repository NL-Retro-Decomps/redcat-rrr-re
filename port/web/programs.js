// Runs the programs of the game in the page. Each is a module of its own (build.sh) and starts with clean memory,
// as a DOS program does; `Module` is the one that runs now.
//
// /data has the game files the player chose once (shell.html copies them in) and /save the pupils' files.
// The browser's IndexedDB keeps both. The first program reads them in; the next ones get /data handed over and read
// only /save again.
const Programs = (() => {
  const canvas = () => document.getElementById('canvas');
  const loaded = {};

  function script(name) {
    loaded[name] = loaded[name] || new Promise((ok, fail) => {
      const s = document.createElement('script');
      s.src = name + '.js';
      s.onload = () => ok(window['program_' + name]);
      s.onerror = () => fail(new Error(name + '.js did not load'));
      document.head.append(s);
    });
    return loaded[name];
  }

  const sync = (fs, populate) => new Promise((ok, fail) => fs.syncfs(populate, (e) => (e ? fail(e) : ok())));

  // the game files in the memory of the program that was there before
  function files(fs) {
    return fs.readdir('/data').filter((n) => n !== '.' && n !== '..')
             .map((n) => [n, fs.readFile('/data/' + n)]);
  }

  // a new instance of a program, ready to start; its exit code goes to ended
  async function make(name, hooks, data) {
    const create = await script(name);
    // SDL keeps listeners and a WebGL context on its canvas: every program gets a new one
    const old = canvas(), fresh = old.cloneNode(false);
    old.replaceWith(fresh);
    const options = {
      canvas: fresh,
      noInitialRun: true,
      setStatus: hooks.status,
      onAbort: hooks.abort,
      onExit: (code) => { if (!options.over) { options.over = true; hooks.ended(code); } },
    };
    const module = await create(options);
    module.FS.mkdir('/data');
    module.FS.mkdir('/save');
    module.FS.mount(module.IDBFS, {}, '/save');
    if (data) for (const [n, d] of data) module.FS.writeFile('/data/' + n, d, { canOwn: true });
    else module.FS.mount(module.IDBFS, {}, '/data');
    await sync(module.FS, true);
    // The program asks for a sync at every file it closes, the last time just before it ends, and its end would
    // cut that off. So its requests are gathered; what is left is written when it has ended (shell.html).
    const write = module.FS.syncfs;
    let waiting = 0;
    module.FS.syncfs = (populate, done) => {
      clearTimeout(waiting);
      waiting = setTimeout(() => { if (!options.over) write.call(module.FS, populate, done); }, 500);
    };
    module.save = () => new Promise((ok, fail) => {
      clearTimeout(waiting);
      write.call(module.FS, false, (e) => (e ? fail(e) : ok()));
    });
    window.Module = module;
    return module;
  }

  // MOTOR.EXE's dispatcher (file image 0x2ff): the code a program ends with names the next one. It goes on
  // whatever the intro returned. The race is still the hand-written one.
  function motor(options) {
    const own = options.filter((o) => o.toUpperCase() !== '/NI' && !o.startsWith('--'));
    const race = options.filter((o) => o.startsWith('--'));        // redcat's own, for tests: --finish
    const intro = !options.some((o) => o.toUpperCase() === '/NI');
    let first = true, begun = !intro;
    const next = (code) => {
      if (!begun) { begun = true; code = 42; }
      if (code === 40) return ['redcat', ['/data', '--stage', ...race]];
      if (code === 43) return ['reken', own];
      if (code !== 42) return null;
      const args = first ? [...own, '/1'] : own;
      first = false;
      return ['rrrmenu', args];
    };
    return { begin: intro ? ['intro', own] : next(42), next };
  }

  return { make, motor, sync, files };
})();
