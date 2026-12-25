;(()=>{
const SR=24000,nap=t=>new Promise(r=>setTimeout(r,t)),b64=u=>{let q='';for(let i=0;i<u.length;i+=8192)q+=String.fromCharCode(...u.subarray(i,i+8192));return btoa(q)};
window.LP=[];window.LR=[];window.LS=[];window.CF=Object.assign({cham:0,docham:0,dai:1,thieu:0,trung:0,cut:0,khongdau:0,gia:0,h429:0,t429:0,nghi:1.3,sttloi:0,lech:0,sot:0},window.CF||{});
const V='bể cá rêu tảo nước trong sạch mình dùng chai này tiện cho hồ nhà mỗi ngày lọc đáy sỏi kính thả viên tan dần vi sinh khoẻ bơi đục mùi tanh thay phần nửa tuần đều nhẹ tay lau bám lâu đỡ cực công rảnh nhìn mát mắt con cây thuỷ sinh lá vàng đèn chiếu sáng nhiều bật tắt giờ giấc cho ăn dư thừa lắng cặn hút bớt châm thêm máy chạy qua đêm sáng ra thấy khác hẳn'.split(' ');
let q=7;const rd=()=>(q=(q*48271)%2147483647)/2147483647;
window.CAU=n=>{const a=[];while(a.length<n){const w=V[Math.floor(rd()*V.length)];if(w!==a[a.length-1])a.push(w)}a[0]=a[0][0].toUpperCase()+a[0].slice(1);return a.join(' ')+'.'};
const R=x=>({status:200,body:JSON.stringify({candidates:[{content:{parts:[{text:x}]}}]})}),E=(st,m,ex)=>({status:st,body:JSON.stringify({error:{code:st,message:m,...(ex||{})}})});
/* tieng gia: moi cau mot tan so rieng nen nghe lai biet dung cau nao */
const ID=new Map(),TX=[];const idOf=t=>{if(!ID.has(t)){ID.set(t,TX.length);TX.push(t)}return ID.get(t)};
const wav=(x,sr)=>{const n=x.length,b=new ArrayBuffer(44+n*2),d=new DataView(b),w=(o,s)=>{for(let i=0;i<s.length;i++)d.setUint8(o+i,s.charCodeAt(i))};w(0,'RIFF');d.setUint32(4,36+n*2,true);w(8,'WAVEfmt ');d.setUint32(16,16,true);d.setUint16(20,1,true);d.setUint16(22,1,true);d.setUint32(24,sr,true);d.setUint32(28,sr*2,true);d.setUint16(32,2,true);d.setUint16(34,16,true);w(36,'data');d.setUint32(40,n*2,true);const o=new Int16Array(b,44);for(let i=0;i<n;i++)o[i]=x[i]*32767;return b64(new Uint8Array(b))};
const tieng=(L)=>{ // L: [[cau, nghi sau]]
  const P=[];let n=0;for(const[t,g]of L){const w=t.split(/\s+/).length,rate=3.3*(1+CF.lech*(rd()-.5)),D=Math.round(w/rate*SR);P.push([t,n,D]);n+=D+Math.round(g*SR)}const x=new Float32Array(n+Math.round(.2*SR));
  for(const[t,a,D]of P){const f=300+23*(idOf(t)%300);for(let i=0;i<D;i++){const s=i/SR,z=(s*3.3)%1;x[a+i]=Math.sin(6.28318530718*f*s)*(z<.86?.5:.12)*Math.min(1,i/200,(D-i)/200)}}return x};
window.TIENG=tieng;window.TXS=TX;window.XOATX=()=>{ID.clear();TX.length=0};
const doc=text=>{let L=text.replace(/\r/g,'').split('\n').map(x=>x.trim()).filter(Boolean),o=[];for(const l of L){const long=/<long pause>/.test(l),t=l.replace(/<[^>]+>/g,'').trim();if(t)o.push([t,long?CF.nghi:.3+rd()*.15])}
  // moi: ban cu khong co the thi dua vao dong trong
  if(CF.sot&&o.length>8){o.splice(5,1)}return o};
const stt=m=>{if(CF.sttloi===2)return new Promise(()=>{});if(CF.sttloi)throw new Error('khong nghe duoc');const u=Uint8Array.from(atob(m.b64),c=>c.charCodeAt(0)),d=new DataView(u.buffer),sr=d.getUint32(24,true),x=new Int16Array(u.buffer.slice(44)),h=Math.round(sr*.01),N=Math.floor(x.length/h),v=[];for(let i=0;i<N;i++){let s=0;for(let j=0;j<h;j++)s+=Math.abs(x[i*h+j]);v.push(s/h>900)}
  const S=[];let a=-1,z=0;for(let i=0;i<=N;i++){if(i<N&&v[i]){if(a<0)a=i;z=i}else if(a>=0&&(i-z>8||i>=N)){if(z-a>12)S.push([a,z+1]);a=-1}}const W=[];
  for(const[p,e]of S){let c=0;for(let i=p*h+1;i<e*h;i++)if((x[i-1]<0)!==(x[i]<0))c++;const f=c/2/((e-p)*h/sr),k=Math.round((f-300)/23),t=TX[k];if(!t)continue;const w=t.split(/\s+/),full=w.length/3.3,g=Math.min(w.length,Math.max(1,Math.round(w.length*((e-p)*.01)/full)));for(let i=0;i<g;i++)W.push({w:w[i],t:p*.01+i*.28,d:.25,c:.9})}LS.push(W.map(y=>y.w).join(' '));return W};
const viet=async t=>{ if(CF.cham)await nap(CF.cham);
  if(/đang nhắc tới điều người làm video không muốn nhắc/.test(t)){LP.push(['sua',t]);const L=[...t.split('Cả bài để tham khảo')[0].matchAll(/^(\d+)\. (.*) \(dính:/gm)];return R(L.map(x=>x[1]+'. '+CAU(x[2].split(' ').length)).join('\n'))}
  if(CF.h429){LP.push(['429',t]);return E(429,'quota')}
  if(/"tieude"/.test(t)){const k=+/Nghĩ (\d+) hướng/.exec(t)[1];LP.push(['y',k,t]);return R(JSON.stringify({chude:'vi sinh hồ cá',huong:Array.from({length:k},(_,i)=>({tieude:'*Vi sinh* hồ cá kiểu '+(i+1),nhac:'vui',mau:'',nhip:2.5,...(/"loi" là/.test(t)?{loi:Array.from({length:6},()=>CAU(13))}:{})}))}))}
  let m=/đúng (\d+) câu, mỗi câu một dòng, mỗi câu (\d+) đến (\d+) chữ/.exec(t);const phu=/chọn đúng (\d+) câu phụ/.exec(t);
  if(m&&phu){const G=[...t.matchAll(/^- Bài (\d+): (.*)$/gm)],cu=[...t.matchAll(/^\[BÀI (\d+)\] \(đang/gm)],sua=/Viết lại từng bài/.test(t),n0=sua?cu.length:Math.max(1,G.length),n=Math.max(1,n0-(sua?0:CF.thieu));LP.push([sua?'canh':'bai',n0,t]);const nb=+m[1],w=Math.round((+m[2]+ +m[3])/2*(sua?1:CF.dai)),B=[];
   for(let i=0;i<n;i++){const L=Array.from({length:nb},()=>CAU(Math.max(4,w)));L[1]='Viên vi sinh '+L[1][0].toLowerCase()+L[1].slice(1);if(CF.gia)L[4]='Giá chỉ 99k một hộp nên anh em cứ yên tâm dùng nhé.';if(CF.trung&&B.length)B.push(B[0].slice());else{if(!CF.khongdau){const p=[3,5,7,8].filter(k=>k<nb-1).slice(0,+phu[1]);for(const k of p)L[k]='~ '+L[k]}B.push(L)}}
   let o=(/\[ĐỌC ẢNH\]/.test(t)&&!sua?'[ĐỌC ẢNH]\n- Viên vi sinh hồ cá 100 viên\n- Mỗi 50 lít nước một viên\n':'')+(/\[SẢN PHẨM\]/.test(t)&&!sua?'[SẢN PHẨM]\nviên vi sinh hồ cá\n':'')+B.map((L,i)=>`[BÀI ${i+1}]\n`+L.join('\n')).join('\n');if(CF.cut)o=o.slice(0,-60);else o+='\n[HẾT]';return R(CF.chu?CF.chu(o):o)}
  if(m||/đúng (\d+) câu, mỗi câu (\d+) đến (\d+) chữ/.test(t)){m=m||/đúng (\d+) câu, mỗi câu (\d+) đến (\d+) chữ/.exec(t);const o=/MỞ ĐẦU: (\d+) câu/.exec(t);LP.push(['chung',o?+o[1]:0,t]);const mo=Array.from({length:o?+o[1]:0},()=>CAU(14)),L=Array.from({length:+m[1]},()=>CAU(Math.round((+m[2]+ +m[3])/2*CF.dai)));if(CF.lap&&mo.length)L[0]=mo[0];return R((o?'[MỞ ĐẦU]\n'+mo.map((x,i)=>(i+1)+'. '+x).join('\n')+'\n':'')+'[BÀI]\n'+L.join('\n')+'\n[HẾT]')}
  if(/Viết thêm đúng (\d+) câu mở đầu/.test(t)){const k=+/Viết thêm đúng (\d+) câu mở đầu/.exec(t)[1];LP.push(['them',k,t]);return R('[MỞ ĐẦU]\n'+Array.from({length:k},(_,i)=>(i+1)+'. '+CAU(14)).join('\n')+'\n[HẾT]')}
  LP.push(['khac',0,t.slice(0,300)]);return R('mình chịu')};
window.THEM=Object.assign(window.THEM||{},{
 korvaState:()=>({ready:true,p:-1,mb:400}),korvaSay:m=>({b64:wav(tieng([[String(m.text||'x'),.05]]),SR)}),tts:m=>({b64:wav(tieng([[String(m.text||'x'),.05]]),SR)}),
 stt,ocr:()=>[['Viên vi sinh hồ cá',.9]],
 gemCall:async m=>{if(!m.body)return{status:200,body:JSON.stringify({models:[{name:'models/gemini-flash-latest',supportedGenerationMethods:['generateContent']},{name:'models/gemini-3.8-flash-tts'}]})};const B=JSON.parse(m.body),t=B.contents[0].parts.map(p=>p.text||'').join('');
  if(/tts/.test(m.model)){if(CF.docham)await nap(CF.docham);if(CF.t429&&LR.length>=CF.t429-1){LR.push(['429']);return E(429,'Quota exceeded',{details:[{quotaId:'GenerateRequestsPerDayPerProjectPerModel-FreeTier'}]})}const L=doc(t),x=tieng(L);LR.push([L.length,+(x.length/SR).toFixed(1),(t.match(/<long pause>/g)||[]).length,(z=>z.voice?z.voice.id||z.voice:z.prebuiltVoiceConfig?z.prebuiltVoiceConfig.voiceName:'')(B.generationConfig.speechConfig.voiceConfig)]);return{status:200,body:JSON.stringify({candidates:[{content:{parts:[{inlineData:{mimeType:'audio/wav',data:wav(x,SR)}}]}}]})}}
  window.MAX=B.generationConfig.maxOutputTokens;return viet(t)},
 gptInfo:()=>({on:!!CF.gpt,plan:!!CF.gpt,email:'a@b.c'}),gptModels:()=>[{id:'gpt-x',name:'GPT'}],gptAsk:async m=>{const r=await viet(m.text);if(r.status!==200)return{err:'quota',msg:'ChatGPT hết lượt'};return{text:JSON.parse(r.body).candidates[0].content.parts[0].text}}
});
})();
