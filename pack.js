const fs = require('fs');

// Один упаковщик для make web (dist) и новой сборки VS Code (build).
function pack(dir) {
  const wasm = fs.readFileSync(dir + '/game.wasm').toString('base64');
  const template = fs.readFileSync('web.html', 'utf8');
  fs.writeFileSync(dir + '/RetroSnake.html', template.replace('WASM_DATA', wasm));
}
module.exports = pack;
if (require.main === module) pack('dist');
