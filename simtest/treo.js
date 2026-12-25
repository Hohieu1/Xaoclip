// 12 video nang, 5 ban moi ban ~20 canh, cham that bang tay: do bam co an khong, luong chinh co dung khong
window.TREO=async function({log,X,nap,wait,Q,tx,dung,S,set}){
 setInterval(()=>{X({op:'kvPut',k:'nhip',v:String(Date.now())}).catch(()=>{})},1000);
 const G={gap:0,lr:0,L:[]};const rf=()=>{const n=performance.now();if(G.lr){const d=n-G.lr;if(d>G.gap)G.gap=d;G.nf=(G.nf||0)+1;if(d>50)G.n50=(G.n50||0)+1;if(d>250)G.L.push([Math.round(G.lr),Math.round(d)])}G.lr=n;requestAnimationFrame(rf)};rf();
 let tg=0;setInterval(()=>{const n=performance.now();if(tg&&n-tg>G.tg)G.tg=n-tg;tg=n},20);G.tg=0;
 const C0=JSON.parse(JSON.stringify(S.clips[0])),K=[...Array(12)].map((_,i)=>'d'+(i+1)),D=k=>14-(k%6);
 const cl=K.map((k,i)=>{const c=JSON.parse(JSON.stringify(C0));c.id='kk'+i;c.src=k;c.a=0;c.b=D(i)-.1;c.texts=[];return c});
 await X({op:'kvPut',k:'proj:dp',v:JSON.stringify({clips:cl,src:K,set:{},gtexts:[]})});
 let pl=[];try{pl=JSON.parse(await X({op:'kvGet',k:'plist'})||'[]')}catch(e){}pl.unshift({id:'dp',name:'12 video',upd:Date.now(),dur:140,n:12,thumb:''});await X({op:'kvPut',k:'plist',v:JSON.stringify(pl)});
 XV.goHome();await nap(1500);let t=performance.now();G.gap=0;Q('[data-open="dp"]').click();
 const co=await wait(()=>S.clips.length>=12&&S.clips.every(c=>S.src[c.src]&&S.src[c.src].w),240000);await log('MO DU AN 12 VIDEO',co,Math.round(performance.now()-t)+'ms','luong chinh dung lau nhat',Math.round(G.gap)+'ms',S.clips.length,Object.keys(S.src).length);await nap(4000);
 const mk=document.createElement('div');mk.style.cssText='position:fixed;left:0;top:0;width:100%;height:46px;z-index:99999;background:#fff;color:#777;font:8px sans-serif;pointer-events:none;padding-top:34px;box-sizing:border-box;overflow:hidden;white-space:nowrap';document.body.appendChild(mk);
 let ph=0,tc=null,ck=null,noi=null;for(const n of['touchstart','pointerdown'])document.addEventListener(n,e=>{if(!tc)tc={at:performance.now(),ts:e.timeStamp,el:e.target}},{capture:true,passive:true});document.addEventListener('click',e=>{if(!ck)ck={at:performance.now(),el:e.target}},true);
 const ten=e=>e?String(e.id||e.dataset&&(e.dataset.k||e.dataset.on)||e.className&&e.className.baseVal||e.className||e.tagName).slice(0,24):'-';
 // cham that: dat toa do, doi ngon tay, do tu luc cham toi luc nut chay va toi luc man hinh ve xong
 const cham=async(nhan,kieu,q,o={})=>{const e=typeof q==='string'?Q(q):q;let x,y;if(Array.isArray(e)){[x,y]=e}else{if(!e){await log('CHAM',nhan,'KHONG THAY NUT');return null}e.scrollIntoView&&o.cuon&&e.scrollIntoView({block:'center',inline:'center'});await nap(o.cuon?300:0);const r=e.getBoundingClientRect();x=r.left+r.width/2;y=r.top+r.height/2}
  tc=ck=null;G.gap=0;G.nf=0;G.n50=0;G.tg=0;G.L=[];const t0=performance.now();if(window.MODE==='npt'){if(kieu!=='BAM')return null;setTimeout(()=>{const z=document.elementFromPoint(x,y)||e,n=performance.now(),at=nBam||n;tc={at:n,ts:at,el:z};z.click();G.xongBam=performance.now()-n},0);var nBam=performance.now()}else mk.textContent='TOADO '+(ph++)+' '+kieu+' '+Math.round(x)+' '+Math.round(y)+' '+(o.them||[]).map(v=>Math.round(v)).join(' ')+' 0 0 0 0 0 0 0 0 0';
  const co=await wait(()=>tc,60000);if(!co){await log('CHAM',nhan,'KHONG CO CHAM');return null}
  const xong=o.xong?await(async()=>{const s=performance.now();while(performance.now()-s<(o.han||9000)){if(o.xong())return performance.now()-tc.ts;await nap(8)}return-1})():null;await nap(o.nghi==null?1500:o.nghi);
  const R={...(window.MODE==='npt'?{chay_nut_ms:Math.round(G.xongBam)}:{}),toi_trang_ms:Math.round(tc.at-tc.ts),bam_an_ms:ck?Math.round(ck.at-tc.ts):-1,vao:ten(tc.el),...(xong==null?{}:{xong_ms:Math.round(xong)}),dung_lau_nhat_ms:Math.round(Math.max(G.gap,G.tg)),khung:G.nf,khung_cham:G.n50,cac_lan_dung:G.L.slice(0,12).map(z=>[z[0]-Math.round(tc.at),z[1]])};await log('CHAM',nhan,R);return R};
 window.CHAM=cham;
 const bai='Hồ cá nhà mình trước đây nước đục suốt\nCá lờ đờ mà mình không biết vì sao\nMình thử thả mấy viên vi sinh này vào\nMỗi lần chỉ cần một viên cho hồ nhỏ\nViên tan từ từ nên không làm cá sốc\nSau vài hôm nước nhìn trong hẳn\nĐáy hồ cũng đỡ cặn bám hơn trước\nMình thay nước ít hơn mà hồ vẫn sạch\nAnh em nuôi cá cảnh có thể thử xem sao\nNhớ xem kỹ hướng dẫn trên bao bì trước khi dùng';
 G.gap=0;t=performance.now();const ok=await dung(bai);await log('DUNG 5 BAN',ok,Math.round((performance.now()-t)/1000)+'s','luong chinh dung lau nhat',Math.round(G.gap)+'ms',G.L.filter(z=>z[1]>700).slice(0,30).map(z=>z[1]));if(!ok){await log('HONG khong dung duoc ban');return}
 await log('CAT TEP',XV.HTTPN,'dung sau khi xong',G.L.slice(-6));await nap(2500);await log('CAC BAN',XV.ONE.D.map(d=>d.sub),'nguon',Object.keys(S.src).length,'trinh phat',document.querySelectorAll('video').length);
 const chay=()=>S.playing&&S.t>.12;
 for(const k of[1,2,0,3,4]){await cham('ban '+(k+1),'BAM',`[data-on="${k}"]`,{cuon:1,xong:chay,nghi:9000});await log('.. dang phat',S.playing,'toi giay',S.t.toFixed(2),'trinh phat',document.querySelectorAll('video').length)}
 await cham('bam dung','BAM','#play',{xong:()=>!S.playing,nghi:1500});await cham('bam phat','BAM','#play',{xong:chay,nghi:6000});await cham('doi ban luc dang phat','BAM','[data-on="1"]',{cuon:1,xong:()=>XV.ONE&&XV.ONE.pick===1,nghi:4000});
 await log('CHUP');await nap(7000);
 if(S.playing)await cham('bam dung 2','BAM','#play',{xong:()=>!S.playing,nghi:800});
 await cham('dung ban nay','BAM','#onk',{cuon:1,xong:()=>Q('#panel').hidden||S.panel!=='one',nghi:2500});
 if(Q('#panel')&&!Q('#panel').hidden)Q('#pok').click();await nap(1200);
 if(window.TREO2&&window.MODE!=='npt')await window.TREO2({log,X,nap,wait,Q,tx,S,set,cham,G,chay});
 await log('CAT TEP CUOI',XV.HTTPN);await log('END');mk.textContent='TOADO HET 0 0 0 0 0 0 0 0 0';await nap(3000)};
