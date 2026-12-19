// Переводим snake.vm в массив байтов C для всех платформ.
const fs=require('fs');
// Индекс команды — её код. От порядка зависят проверки диапазонов в vm.h.
const ops='push get set jump jz add sub mod eq lt and or read write rand input wait'.split(' ');
// Убираем комментарии после # и делим программу на слова.
const tokens=fs.readFileSync('snake.vm','utf8').replace(/#.*/g,'').trim().split(/\s+/);
const labels=new Map(), vars=new Map();
let code=[];
// Первый проход вычисляет адреса меток. Второй подставляет их в команды перехода.
for(let pass=0;pass<2;pass++){
  code=[];
  for(let i=0;i<tokens.length;i++){
    let word=tokens[i], n;
    // Метка обозначает смещение в байтах и сама не занимает места.
    if(word.endsWith(':')){
      if(!pass && labels.has(word.slice(0,-1))) throw Error(word);
      labels.set(word.slice(0,-1),code.length);
      continue;
    }
    // Число означает PUSH — положить значение на стек.
    if(/^\d+$/.test(word)){n=Number(word);word='push'}
    else if(word==='get'||word==='set'){
      let name=tokens[++i];
      // При первом обращении выделяем переменной индекс в массиве v.
      if(!vars.has(name))vars.set(name,vars.size);
      n=vars.get(name);
    }else if(word==='jump'||word==='jz'){
      let name=tokens[++i];
      // Временный ноль сохраняет длину команды, даже если метка встретится ниже.
      n=pass?labels.get(name):0;
    }
    let op=ops.indexOf(word);
    if(op<0)throw Error(word);
    code.push(op);
    // Кодируем 16-битный аргумент младшим байтом вперёд, как ожидает vm.h.
    if(op<5){
      if(!Number.isInteger(n)||n>65535)throw Error(tokens[i]);
      code.push(n&255,n>>8);
    }
  }
}
// Проверяем, что программа и переменные поместятся в память ВМ.
if(vars.size>64||code.length>65535)throw Error("size");
// Генерируем имена команд, индексы переменных и байткод из одного источника.
fs.writeFileSync('program.h', '// Создано asm.js. Правила меняйте в snake.vm.\n// Коды инструкций интерпретатора.\nenum {'+ops.map(x=>'OP_'+x.toUpperCase()).join(',')+'};\n// Индексы переменных в массиве v.\n'+
  [...vars].map(([x,i])=>'#define V_'+x+' '+i).join('\n')+
  '\n// Байткод игры. Переходы указывают на смещения в этом массиве.\nstatic const unsigned char code[]={'+code.join(',')+'};\n');
