(async()=>{const X=m=>window.webkit.messageHandlers.xc.postMessage(m),LG=[];let B=0;
const log=async(...a)=>{LG.push(a.map(x=>typeof x==='string'?x:JSON.stringify(x)).join(' '));try{await X({op:'kvPut',k:'simlog'+B,v:LG.join('\n')})}catch(e){}};
try{B=+(await X({op:'kvGet',k:'simboot'})||0)}catch(e){}await X({op:'kvPut',k:'simboot',v:String(B+1)});
window.addEventListener('error',e=>log('JSERR',e.message,e.lineno));await log('BOOT',B);window.confirm=()=>true;const nap=t=>new Promise(r=>setTimeout(r,t));await nap(3000);if(B>0){await log('END');return}
try{const f=new File([Uint8Array.from(atob(CLIP),c=>c.charCodeAt(0))],'rot.mp4',{type:'video/mp4'});await XV.importFiles([f]);await nap(2500);const S=XS;await log('SRC',S.clips.length,Object.values(S.src).map(s=>[s.w,s.h,s.dur]),new Date().toISOString(),'VE',typeof VideoEncoder,typeof VideoDecoder);
const px=(v)=>{const c=document.createElement('canvas');c.width=12;c.height=20;const g=c.getContext('2d',{willReadFrequently:true});g.drawImage(v,0,0,12,20);return g.getImageData(0,0,12,20).data};


const L=XV.CXG,o=document.createElement('canvas');o.width=960;o.height=880;const x=o.getContext('2d');await log('PHONG',XV.FONTS_OK.size,'mau',L.length);
L.forEach((i,n)=>{const c=document.createElement('canvas');c.width=1080;c.height=1920;const g=c.getContext('2d'),r=g.createLinearGradient(0,0,1080,1920);r.addColorStop(0,'#6d7f6a');r.addColorStop(1,'#b99a86');g.fillStyle=r;g.fillRect(0,0,1080,1920);const t=XV.newText('Hồ cá nhà mình đục mãi không trong nổi',{t0:0,t1:3,an:'',ao:'',y:.83,cap:1,sz:XV.capSz()});XV.tplApply(t,XV.TPL[i]);t.sz=XV.capSz();XV.drawText(g,t,1080,1920,1.45,3);x.drawImage(c,140,1450,800,290,(n%4)*240,Math.floor(n/4)*146,240,87*1.6)});
const u=o.toDataURL('image/jpeg',.72).split(',')[1];for(let i=0;i<u.length;i+=3000)await log('ANH '+String(i/3000).padStart(3,'0')+' '+u.slice(i,i+3000));
await log('END')}catch(e){await log('HONG',String(e&&e.message||e),String(e&&e.stack||'').slice(0,300))}})();