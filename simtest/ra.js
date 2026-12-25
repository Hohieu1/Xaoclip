// ra lai cac cho chua thu o ban 16.0: mo lai du an co giong doc va nhac, sang app khac roi quay lai, bam doi ban lien tuc (bo nho), video hon 12 phut
window.RA=async({log,X,nap,wait,Q,tx,dung,S,set})=>{
 let g0=0,lr=0;const rf=()=>{const n=performance.now();if(lr)g0=Math.max(g0,n-lr);lr=n;requestAnimationFrame(rf)};rf();
 // nghe that: moi nguon tieng dang phat deu noi them vao mot may do
 const P=AudioBufferSourceNode.prototype,o=P.start;let AN=null;P.start=function(...a){try{if(!AN||AN.context!==this.context){AN=this.context.createAnalyser();AN.fftSize=2048}this.connect(AN)}catch(e){}return o.apply(this,a)};
 const nghe=async ms=>{const u=new Float32Array(2048),t0=performance.now(),M=[];while(performance.now()-t0<ms){await nap(80);if(AN&&S.playing){AN.getFloatTimeDomainData(u);let e=0;for(const x of u)e+=x*x;M.push(Math.sqrt(e/2048))}}return M.length?[+(M.reduce((a,b)=>a+b,0)/M.length).toFixed(3),+Math.max(...M).toFixed(3),M.length]:null};
 const st=async()=>{let q=null;try{q=XV.NPV?await X({op:'npStat',id:XV.NPV.id}):null}catch(e){}return q&&{khung:q.n,bo:q.drop,loi:q.err,tieng:q.snd&&q.snd.note}};
 const tom=()=>({doan:S.clips.length,giong:S.clips.filter(c=>c.voice&&S.voices[c.voice]&&S.voices[c.voice].buf).length,mat_giong:S.clips.filter(c=>c.voice&&!(S.voices[c.voice]&&S.voices[c.voice].buf)).length,nhac:S.music&&[S.music.name,+S.music.dur.toFixed(1),!!S.music.buf],chu:S.clips.reduce((a,c)=>a+(c.texts||[]).length,0)});
 const phat=async(ten,ms=3500)=>{if(S.playing){Q('#play').click();await nap(500)}const t=performance.now();g0=0;Q('#play').click();const ok=await wait(()=>S.playing&&S.t>.15,9000),ra=Math.round(performance.now()-t);const n=await nghe(ms);await log('PHAT',ten,{chay:ok,sau_ms:ra,giay:+S.t.toFixed(2),nghe_tb_max:n,may:await st(),chip:!!XV.NPV,vi_sao:XV.NPI.why,off:XV.NPI.off,log:XV.NPI.log.slice(-3),dung_lau:Math.round(g0)});if(S.playing)Q('#play').click();await nap(500)};
 const bai='Hồ cá nhà mình đục mãi không trong\nMình thử thay cái máy lọc này\nChạy êm mà nước trong hẳn sau một đêm';
 if(!await dung(bai)){await log('HONG khong dung duoc');return}await nap(1500);
 const pid=S.pid;Q('[data-on="1"]').click();await nap(2500);if(S.playing)Q('#play').click();await nap(400);Q('#onk').click();await nap(1500);if(Q('#panel')&&!Q('#panel').hidden)Q('#pok').click();await nap(800);
 const T1=tom();await phat('truoc khi dong');
 // 1. dong roi mo lai du an
 XV.goHome();await nap(2500);let t=performance.now();g0=0;Q('[data-open="'+pid+'"]').click();const mo=await wait(()=>S.pid===pid&&S.clips.length>=T1.doan&&S.clips.every(c=>S.src[c.src])&&Q('#home').hidden,60000);await nap(2500);
 await log('MO LAI',mo,Math.round(performance.now()-t-2500)+'ms','dung lau',Math.round(g0),'truoc',T1,'sau',tom(),'giong nhau',JSON.stringify(T1)===JSON.stringify(tom()),XV.HTTPN);await phat('sau khi mo lai');
 // 2. mo lai 5 ban da cat
 XV.act.one();await nap(1200);const bk=Q('#onbk');await log('NUT MO LAI',bk&&bk.textContent);if(bk){bk.click();const r=await wait(()=>document.querySelectorAll('[data-on]').length>=5,60000);await nap(1200);await log('MO LAI 5 BAN',r,document.querySelectorAll('[data-on]').length,XV.HTTPN,XV.ONE&&XV.ONE.D.map(d=>[JSON.parse(d.st.j).clips.length,d.st.mu&&!!d.st.mu.buf]));for(const k of[2,4]){Q('[data-on="'+k+'"]').click();const c=await wait(()=>S.playing&&S.t>.15,9000);await log('BAN',k+1,c,await nghe(2500),tom())}if(S.playing)Q('#play').click();await nap(500)}
 // 3. sang app khac luc dang phat, quay lai bam phat
 const nen=async ten=>{const n=(nen.n=(nen.n||0)+1);await log('DOI NEN '+n+' '+ten);const di=await wait(()=>document.hidden,25000);const ve=await wait(()=>!document.hidden,90000);await nap(2500);await log('VE LAI',ten,{di,ve,phat:S.playing,ac:XV.ACF?XV.ACF().state:'',giay:+S.t.toFixed(2)})};
 S.t=0;XV.refreshF(false);await nap(500);Q('#play').click();await nap(2000);await nen('luc dang phat');await phat('sau khi quay lai 1');
 S.t=0;XV.refreshF(false);await nap(900);await nen('luc dang dung');await phat('sau khi quay lai 2');await log('CHUP');await nap(8000);
 // 4. xuat 5 ban, sang app khac giua chung
 if(!XV.ONE){XV.act.one();await nap(900);const b=Q('#onbk');if(b){b.click();await wait(()=>document.querySelectorAll('[data-on]').length>=5,60000);await nap(1000)}}
 t=performance.now();Q('#onall').click();await nap(2500);const rt=await wait(()=>XV.XBG,120000);await log('XUAT ranh tay',rt,Math.round((performance.now()-t)/1000)+'s',tx('#xt').slice(0,80));await nap(4000);await nen('luc dang xuat');await log('XUAT sau khi quay lai',tx('#xt').slice(0,120),tx('#exp'));const x=await wait(()=>!XV.XBG&&/Xong|dừng|lỗi/i.test(tx('#xh')+tx('#toast')),600000);await nap(2000);await log('XUAT XONG',x,Math.round((performance.now()-t)/1000)+'s',tx('#xh'),tx('#xt').slice(0,220),S.outs.map(o=>[o.k,Math.round(o.size/1e5)/10+'MB']));if(!Q('#xo').hidden){const e=Q('#xstop');e&&e.click()}await nap(800);
 // 5. bam doi ban, phat dung lien tuc: bo nho co phinh khong
 await log('BEN bat dau');if(!XV.ONE){XV.act.one();await nap(900);const b=Q('#onbk');if(b){b.click();await wait(()=>document.querySelectorAll('[data-on]').length>=5,60000);await nap(1000)}}
 g0=0;let loi=0;for(let i=0;i<70;i++){const e=Q('[data-on="'+(i%5)+'"]');if(!e){loi++;break}e.click();await nap(650);if(i%3===0){Q('#play').click();await nap(150)}if(i%10===9)await log('BEN',i+1,'dung lau',Math.round(g0),'video',document.querySelectorAll('video').length,'giong',Object.keys(S.voices).length,'nut DOM',document.querySelectorAll('*').length,'log',XV.NPI.log.length)}
 if(S.playing)Q('#play').click();await log('BEN xong',{loi,off:XV.NPI.off,log:XV.NPI.log.slice(-4)});await nap(14000);
 if(Q('#panel')&&!Q('#panel').hidden)Q('#pok').click();
 // 6. video hon 12 phut
 const C0=JSON.parse(JSON.stringify(S.clips[0]));Object.assign(C0,{id:'kk1',src:'dai',a:0,texts:[],voice:null,tr:'',vol:1});C0.b=XV_DAI-.1;await X({op:'kvPut',k:'proj:dl',v:JSON.stringify({clips:[C0],src:['dai'],set:{},gtexts:[]})});let pl=[];try{pl=JSON.parse(await X({op:'kvGet',k:'plist'})||'[]')}catch(e){}pl.unshift({id:'dl',name:'Video dai',upd:Date.now(),dur:XV_DAI,n:1,thumb:''});await X({op:'kvPut',k:'plist',v:JSON.stringify(pl)});
 XV.goHome();await nap(2500);t=performance.now();g0=0;Q('[data-open="dl"]').click();const co=await wait(()=>S.src.dai&&S.clips.length&&S.clips[0].src==='dai',120000);await log('MO VIDEO DAI',co,Math.round(performance.now()-t)+'ms','dung lau',Math.round(g0),S.src.dai&&[S.src.dai.w,S.src.dai.h,+S.src.dai.dur.toFixed(1)]);await nap(3500);
 if(co){S.t=S.src.dai.dur-40;XV.refreshF(true);await nap(2500);await phat('gan cuoi video dai');S.t=400;S.sel=S.clips[0].id;XV.refreshF(false);await nap(900);g0=0;t=performance.now();Q('#tools [data-k=split]').click();await nap(900);await log('TACH VIDEO DAI',S.clips.length,S.clips.map(c=>[+c.a.toFixed(2),+c.b.toFixed(2)]),'dung lau',Math.round(g0));
  g0=0;t=performance.now();let cat=null;try{cat=await XV.sceneCutsF(S.src.dai,100,164,1,()=>{})}catch(e){cat=String(e)}await log('TIM CHO DOI CANH 64 giay',Math.round(performance.now()-t)+'ms','dung lau',Math.round(g0),Array.isArray(cat)?cat.map(x=>+x.toFixed(2)):cat,'trinh phat',document.querySelectorAll('video').length)}
};
