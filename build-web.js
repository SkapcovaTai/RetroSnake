const fs = require('fs');
const {execFileSync} = require('child_process');
process.chdir(__dirname);
fs.mkdirSync('build', {recursive:true});

console.log('[1/3] snake.vm -> program.h');
require('./asm.js');

console.log('[2/3] Compiling main.c + vm.h + program.h -> build/game.wasm');
execFileSync(process.argv[2] || 'zig', [
  'cc', '-target', 'wasm32-freestanding', '-std=c99', '-O3', '-nostdlib',
  '-Wl,--no-entry', '-Wl,--export=frame', '-Wl,--export-memory',
  'main.c', '-o', 'build/game.wasm'
], {stdio:'inherit'});

console.log('[3/3] web.html + game.wasm -> build/RetroSnake.html');
require('./pack.js')('build');
