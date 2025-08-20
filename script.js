// script.js - in-browser pipeline (fits screenshots)
function tokenize(src){
  const re=/\s*([A-Za-z_]\w*|\d+|==|=|[\+\-\*\/\(\)])/g;
  let m,tokens=[]; while((m=re.exec(src))){ tokens.push(m[1]); }
  return tokens;
}
function symtabFrom(tokens){
  const map=new Map(), rows=[]; let i=1;
  tokens.forEach(tok=>{ if(/^[A-Za-z_]\w*$/.test(tok) && !map.has(tok)){ map.set(tok,`id${i}`); rows.push({id:`id${i}`,var:tok,type:'float'}); i++; } });
  return {map,rows};
}
function normalize(src, map){ return src.replace(/[A-Za-z_]\w*/g, m=> map.get(m)||m ); }

// Parser
function parse(tokens){
  let p=0;
  function peek(){return tokens[p];}
  function eat(x){ if(x && peek()!=x) throw Error(`expected ${x} got ${peek()}`); return tokens[p++]; }
  function factor(){
    if(/^\d+$/.test(peek())) return {type:'num',v:eat()};
    if(/^[A-Za-z_]\w*$/.test(peek())) return {type:'id',v:eat()};
    if(peek()=='('){ eat('('); const e=expr(); eat(')'); return e; }
    throw Error('bad token '+peek());
  }
  function term(){
    let n=factor();
    while(peek()=='*'||peek()=='/'){ const op=eat(); n={type:'bin',op,left:n,right:factor()}; }
    return n;
  }
  function expr(){
    let n=term();
    while(peek()=='+'||peek()=='-'){ const op=eat(); n={type:'bin',op,left:n,right:term()}; }
    return n;
  }
  const id=eat(); eat('='); const tree={type:'assign',id:{type:'id',v:id},right:expr()};
  return tree;
}

// IR
function genTAC(ast){
  let code=[], t=0;
  function g(n){
    if(n.type=='num'||n.type=='id') return n.v;
    if(n.type=='bin'){
      const a=g(n.left), b=g(n.right), tmp=`t${++t}`;
      code.push(`${tmp} = ${a} ${n.op} ${b}`);
      return tmp;
    }
    if(n.type=='assign'){
      const r=g(n.right);
      code.push(`${n.id.v} = ${r}`);
    }
  }
  g(ast); return code;
}

// Optimize: constant folding
function optimize(tac){
  const out=[];
  tac.forEach(line=>{
    const m=line.match(/(t\d+)\s*=\s*(\d+)\s*([\+\-\*\/])\s*(\d+)/);
    if(m){
      const a=parseInt(m[2]), b=parseInt(m[4]);
      let r=0; switch(m[3]){case '+':r=a+b;break;case '-':r=a-b;break;case '*':r=a*b;break;case '/':r=Math.floor(a/b);break;}
      out.push(`${m[1]} = ${r}    // constant folded`);
    } else out.push(line);
  });
  return out;
}

// Codegen
function genAsm(tac){
  const as=[];
  tac.forEach(line=>{
    const m=line.match(/^(\w+)\s*=\s*(.+)$/);
    if(!m) return;
    const lhs=m[1], rhs=m[2].replace(/\/\/.*$/,'').trim();
    const opm=rhs.match(/^(\S+)\s*([\+\-\*\/])\s*(\S+)$/);
    if(opm){
      as.push(`LOAD R1, ${opm[1]}`);
      const op={'+':'ADD','-':'SUB','*':'MUL','/':'DIV'}[opm[2]];
      as.push(`${op} R1, ${opm[3]}`);
      as.push(`STORE ${lhs}, R1`);
    }else{
      as.push(`MOV ${lhs}, ${rhs}`);
    }
  });
  return as;
}

// Draw tree
function drawTree(canvas, node){
  const ctx=canvas.getContext('2d');
  ctx.clearRect(0,0,canvas.width,canvas.height);
  const levels=[];
  function traverse(n,d=0){ if(!levels[d]) levels[d]=[]; levels[d].push(n); if(n.type=='bin'||n.type=='assign'){ if(n.type=='assign'){ traverse(n.id,d+1); traverse(n.right,d+1);} else { traverse(n.left,d+1); traverse(n.right,d+1);} } }
  traverse(node);
  const spacingY=canvas.height/(levels.length+1);
  const pos=new Map();
  levels.forEach((lv,di)=>{
    const spacingX=canvas.width/(lv.length+1);
    lv.forEach((n,i)=>{ pos.set(n,{x:(i+1)*spacingX,y:(di+1)*spacingY}); });
  });
  ctx.strokeStyle='#374151'; ctx.lineWidth=2;
  function drawEdge(a,b){ ctx.beginPath(); ctx.moveTo(a.x,a.y); ctx.lineTo(b.x,b.y); ctx.stroke(); }
  function rec(n){
    const p=pos.get(n);
    if(n.type=='assign'){ drawEdge(p,pos.get(n.id)); drawEdge(p,pos.get(n.right)); rec(n.id); rec(n.right); }
    else if(n.type=='bin'){ drawEdge(p,pos.get(n.left)); drawEdge(p,pos.get(n.right)); rec(n.left); rec(n.right); }
    drawNode(p.x,p.y,label(n));
  }
  function label(n){ if(n.type=='assign')return '='; if(n.type=='bin')return n.op; return n.v; }
  function drawNode(x,y,t){
    ctx.beginPath(); ctx.arc(x,y,18,0,Math.PI*2); ctx.fillStyle='#ef4444'; ctx.fill(); ctx.strokeStyle='#991b1b'; ctx.stroke();
    if(!isNaN(parseInt(t)) || /^[a-zA-Z_]/.test(t)){ ctx.fillStyle='#10b981'; ctx.beginPath(); ctx.arc(x,y,18,0,Math.PI*2); ctx.fill(); ctx.strokeStyle='#065f46'; ctx.stroke(); }
    ctx.fillStyle='#fff'; ctx.font='bold 12px Segoe UI'; ctx.textAlign='center'; ctx.textBaseline='middle'; ctx.fillText(t,x,y);
  }
  rec(node);
}

function render(expr){
  const tokens=tokenize(expr);
  const sym=symtabFrom(tokens);
  const norm=normalize(expr, sym.map);
  // UI: symbol table
  const tbody=document.querySelector('#symtab tbody'); tbody.innerHTML='';
  sym.rows.forEach((r,i)=>tbody.insertRow().innerHTML=`<td>${i+1}</td><td>${r.var}</td><td>${r.type}</td>`);
  // tokens chips
  const chips=document.getElementById('tokens'); chips.innerHTML=''; tokens.forEach((t,i)=>{ const c=document.createElement('span'); c.className='chip'; c.textContent=t; chips.appendChild(c); });
  document.getElementById('normalized').textContent = norm;
  // parse
  const ast=parse(tokens);
  drawTree(document.getElementById('tree'), ast);
  drawTree(document.getElementById('treeSem'), ast);
  // semantic/vars
  const vbody=document.querySelector('#vartab tbody'); vbody.innerHTML='';
  sym.rows.forEach(r=> vbody.insertRow().innerHTML=`<td>${r.id}</td><td>${r.var}</td><td>${r.type}</td>`);
  // tac
  const tac=genTAC(ast); document.getElementById('tac').textContent=tac.join('\n');
  const opt=optimize(tac); document.getElementById('tacOpt').textContent=opt.join('\n');
  const asm=genAsm(opt); document.getElementById('asm').textContent=asm.join('\n');
}

document.getElementById('demo').onclick=()=>{
  document.getElementById('expr').value='area = length * width + height * depth';
};
document.getElementById('run').onclick=()=>render(document.getElementById('expr').value||'area = length * width + height * depth');
// initial
document.getElementById('expr').value='area = length * width + height * depth';
render(document.getElementById('expr').value);
