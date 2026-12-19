// Через модуль Node.js читаем шаблон и собранный двоичный модуль.
const fs=require('fs');
// Встраиваем байты в виде текста Base64. Итоговый HTML можно открыть двойным щелчком.
fs.writeFileSync('dist/RetroSnake.html',fs.readFileSync('web.html','utf8')
  .replace('WASM_DATA',fs.readFileSync('dist/game.wasm').toString('base64')));
