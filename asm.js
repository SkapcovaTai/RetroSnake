// Two passes: resolve labels, then encode one byte per opcode and LE16 operands.
const fs=require('fs');
const ops='push get set jump jz add sub mod eq lt and or read write rand input wait'.split(' ');
const tokens=fs.readFileSync('snake.vm','utf8').replace(/#.*/g,'').trim().split(/\s+/);
const labels=new Map(), vars=new Map();
let code=[];
for(let pass=0;pass<2;pass++){
  code=[];
  for(let i=0;i<tokens.length;i++){
    let word=tokens[i], n;
    if(word.endsWith(':')){
      if(!pass && labels.has(word.slice(0,-1))) throw Error(word);
      labels.set(word.slice(0,-1),code.length);
      continue;
    }
    if(/^\d+$/.test(word)){n=Number(word);word='push'}
    else if(word==='get'||word==='set'){
      let name=tokens[++i];
      if(!vars.has(name))vars.set(name,vars.size);
      n=vars.get(name);
    }else if(word==='jump'||word==='jz'){
      let name=tokens[++i];
      n=pass?labels.get(name):0;
    }
    let op=ops.indexOf(word);
    if(op<0)throw Error(word);
    code.push(op);
    if(op<5){
      if(!Number.isInteger(n)||n>65535)throw Error(tokens[i]);
      code.push(n&255,n>>8);
    }
  }
}
if(vars.size>64||code.length>65535)throw Error("size");
fs.writeFileSync('program.h', 'enum {'+ops.map(x=>'OP_'+x.toUpperCase()).join(',')+'};\n'+
  [...vars].map(([x,i])=>'#define V_'+x+' '+i).join('\n')+
  '\nstatic const unsigned char code[]={'+code.join(',')+'};\n');
