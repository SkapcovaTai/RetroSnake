const fs=require('fs');
fs.writeFileSync('dist/RetroSnake.html',fs.readFileSync('web.html','utf8')
  .replace('WASM_DATA',fs.readFileSync('dist/game.wasm').toString('base64')));
