(async()=>{const X=m=>window.webkit.messageHandlers.xc.postMessage(m),nap=t=>new Promise(r=>setTimeout(r,t)),LG=[];let n=0;
const log=async(...a)=>{LG.push(a.map(x=>typeof x==='string'?x:JSON.stringify(x)).join(' '));try{await X({op:'kvPut',k:'simlog'+BOOT,v:LG.join('\n')})}catch(e){}};
let BOOT=0;try{BOOT=+(await X({op:'kvGet',k:'simboot'})||0)}catch(e){}await X({op:'kvPut',k:'simboot',v:String(BOOT+1)});
window.addEventListener('error',e=>log('JSERR',e.message,(e.filename||'').slice(-20),e.lineno));window.addEventListener('unhandledrejection',e=>log('REJ',String(e.reason&&e.reason.message||e.reason)));
await log('BOOT',BOOT,XC_VER,navigator.userAgent);if(BOOT>0){await log('MO LAI LAN 2 = trang web da bi tat');return}
const T=(p,ms)=>Promise.race([p,nap(ms).then(()=>{throw new Error('qua '+ms/1000+'s')})]),U=(s,t,nm)=>{const u=Uint8Array.from(atob(s),c=>c.charCodeAt(0));return new File([u],nm,{type:t})};
try{await nap(1500);
// 2 mo du an bang anh
document.querySelector('#hnew').click();await nap(900);const fv=document.querySelector('#fv'),put=async fs=>{const d=new DataTransfer();fs.forEach(f=>d.items.add(f));fv.files=d.files;fv.dispatchEvent(new Event('change'))};
await put(SIMD.im.map((b,i)=>U(b,'image/jpeg','a'+i+'.jpg')));for(let i=0;i<40&&XS.clips.length<4;i++)await nap(500);await log('ANH',XS.clips.length);await nap(1500);try{await log('MAU TRUOC',(await XV.lrOwn()).p,XS.clips.map(c=>[c.a,c.b]))}catch(e){await log('MAU TRUOC',e.message)}
// 3 mo tung muc
const skip=new Set(['photo','cam','overlay','extract','back','music0']),ks=Object.keys(XV.act).filter(k=>!skip.has(k));let ok=0;for(const k of ks){try{XS.editT=null;XS.sel=/^(speed|vol|anim|tf|crop|fx|bok|msk|rev|split|imgd|dup|voice|sfx|rmbg|mblur|ers|track|stab)$/.test(k)&&XS.clips[0]?XS.clips[0].id:null;await T(Promise.resolve(XV.act[k]()),4000).catch(e=>log('CHAM',k,e.message));await nap(260);ok++;const c=document.querySelector('#panel');if(!c.hidden){const x=document.querySelector('#pok,#px');x&&x.click()}}catch(e){await log('LOI MUC',k,e.message)}if(ok%6===0){let m='';try{m=(await XV.lrOwn()).p}catch(e){m=e.message}await log('da mo',ok,k,m)}}await log('MO MUC',ok,'/',ks.length,'doan',XS.clips.length);
// 4 buoc hoc thao tac
for(const k of [...XV.LSV.map(p=>p.k),...Object.keys(XV.LSMORE)])if(!['them','overlay','extract','exp','cover'].includes(k)){try{XV.lsOpen(k);await nap(200)}catch(e){await log('LOI BUOC',k,e.message)}}await log('BUOC xong');
document.querySelector('#coach')&&XV.coGo({name:'x',steps:[{k:'trans'},{k:'adjust'},{k:'addt'}]},0);await nap(4000);await log('THANH BUOC',document.querySelector('#coach').textContent);await nap(2500);
// 5 hoc theo video: thu doc video that
try{const f=U(SIMD.v,'video/mp4','v.mp4');const u=URL.createObjectURL(f),v=document.createElement('video');v.muted=true;v.playsInline=true;v.src=u;document.body.appendChild(v);await T(new Promise((r,j)=>{v.onloadeddata=r;v.onerror=()=>j(new Error('may ao khong giai ma duoc'))}),15000);await log('VIDEO doc duoc',v.videoWidth,v.duration);v.remove()}catch(e){await log('VIDEO',e.message)}
try{const s={id:'z',blob:U(SIMD.v,'video/mp4','v.mp4')},fs=new XV.FrameSrc(s);await T(fs.init(),15000);const c=await T(fs.frameAt(2),20000);await log('FRAMESRC ok',c.width,c.height)}catch(e){await log('FRAMESRC',e.message)}
XV.act.learn();await nap(2500);await log('BANG HOC',document.querySelector('#pb').innerText.slice(0,80));
// 6 nhac tu dung + mau
try{const b=await T(XV.moodBuf2('soidong'),30000);await log('NHAC',b.duration,XV.lrMusic(b,0,12,[]))}catch(e){await log('NHAC loi',e.message)}
try{const o=await T(XV.lrOwn(),20000),d=XV.lrLut(o,{p:[.2,.5,.8],b:[0,-.03,-.05],r:[0,.03,.03],s:.15});await log('MAU',o.p,d.length,JSON.stringify(XS.look).slice(0,300),JSON.stringify(XS.clips[0]).slice(0,500))}catch(e){await log('MAU loi',e.message)}
XV.goHome();await nap(3000);await log('VE NHA_',!document.querySelector('#home').hidden);try{// 1 doc chu bang Vision that
const O=[];let t0=performance.now();for(const f of SIMD.f.slice(0,1))O.push(await T(X({op:'ocr',b64:f}),150000));await log('OCR',O.length,'khung',Math.round((performance.now()-t0)/O.length)+'ms/khung');await X({op:'kvPut',k:'simocr',v:JSON.stringify(O)});
for(const [k,b] of SIMD.p.slice(4)){const r=await T(X({op:'ocr',b64:b}),150000),g=XV.lsPanel(r.map(a=>({s:a[0],c:a[1],x:a[2],y:a[3],w:a[4],h:a[5]})));await log('BANG',k||'thanh nut','->',g&&g.k===k?'DUNG':'SAI',g,k===(g&&g.k)?'':r.map(a=>a[0]).join('|'))}
}catch(e){await log('OCR',e.message)}
await nap(1500);await log('END')}catch(e){await log('HONG',e.message,e.stack)}})();
