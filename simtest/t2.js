// sua that bang tay tren du an 12 video, ban 20 canh co giong doc va phu de
window.TREO2=async({log,X,nap,wait,Q,tx,S,set,cham,G,chay})=>{
 const giua=()=>{const e=[...document.querySelectorAll('#vrow .clip')].find(e=>{const r=e.getBoundingClientRect();return r.left<innerWidth/2-14&&r.right>innerWidth/2+30});const r=e.getBoundingClientRect();return[Math.min(r.right-26,innerWidth/2+22),r.top+r.height/2]},yen=async()=>{if(S.playing)Q('#play').click();await nap(900)};
 await yen();S.sel=null;S.editT=null;S.t=4.2;XV.refreshF(false);await nap(2500);await log('SUA',S.clips.length,'doan',S.clips.flatMap(c=>c.texts||[]).length,'chu',S.clips.filter(c=>c.voice).length,'doan co giong','trinh phat',document.querySelectorAll('video').length);
 await cham('chon doan','BAM',giua(),{xong:()=>!!S.sel,nghi:900});let n0=S.clips.length;
 await cham('tach','BAM','#tools [data-k=split]',{cuon:1,xong:()=>S.clips.length>n0,nghi:900});
 {const h=Q('#vrow .clip.sel .h.r');if(h){const r=h.getBoundingClientRect(),c=S.clips.find(c=>c.id===S.sel),b0=c.b,x=Math.min(r.left+r.width/2,innerWidth-12);await cham('keo cat','KEO',[x,r.top+r.height/2],{them:[x-60,r.top+r.height/2,1400],xong:()=>c.b!==b0,nghi:3000});await log('.. cat',b0.toFixed(2),'->',c.b.toFixed(2))}}
 const H=S.clips.length,s0=JSON.stringify(S.clips.map(c=>c.b));await cham('quay lai','BAM','#undo',{xong:()=>JSON.stringify(S.clips.map(c=>c.b))!==s0,nghi:900});
 S.sel=null;XV.refreshF(true);await nap(500);const y=Q('#vrow').getBoundingClientRect().top+24;let t0=S.t;await cham('vuot','VUOT',[330,y],{them:[90,y],nghi:3500});await log('.. troi',t0.toFixed(2),'->',S.t.toFixed(2));t0=S.t;await cham('keo cham','KEO',[330,y],{them:[80,y,2600],nghi:3800});await log('.. keo',t0.toFixed(2),'->',S.t.toFixed(2));
 const p0=S.pps;await cham('chum','CHUM',[200,y],{them:[80,300],nghi:3200});await log('.. phong',p0.toFixed(0),'->',S.pps.toFixed(0));
 await cham('bam lien tuc nut phat','BAMNHANH','#play',{nghi:2500});await yen();
 for(const k of['audio','text','look','ai']){const b=document.querySelector('#tools [data-k="'+k+'"]');if(!b){await log('khong thay',k);continue}await cham('nut '+k,'BAM',b,{cuon:1,xong:()=>S.mode===k,nghi:500});const bk=Q('#tools [data-k=back]');if(bk)bk.click();await nap(400)}
 await cham('phat','BAM','#play',{xong:chay,nghi:5000});await cham('dung','BAM','#play',{xong:()=>!S.playing,nghi:800});await log('CHUP');await nap(5000)};
