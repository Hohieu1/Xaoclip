(async()=>{const X=m=>window.webkit.messageHandlers.xc.postMessage(m),LG=[];let B=0;
const log=async(...a)=>{LG.push(a.map(x=>typeof x==='string'?x:JSON.stringify(x)).join(' '));try{await X({op:'kvPut',k:'simlog'+B,v:LG.join('\n')})}catch(e){}};
try{B=+(await X({op:'kvGet',k:'simboot'})||0)}catch(e){}await X({op:'kvPut',k:'simboot',v:String(B+1)});
window.addEventListener('error',e=>log('JSERR',e.message,e.lineno));await log('BOOT',B);window.confirm=()=>true;const nap=t=>new Promise(r=>setTimeout(r,t));await nap(3000);
try{if(B>0){await log('INFO',await X({op:'gptInfo'}));await log('ASK',await X({op:'gptAsk',model:'tot',text:'xin chào'}));await log('END');return}
await log('INFO',await X({op:'gptInfo'}));
await log('CHUA DN',await X({op:'gptModels'}));
for(const n of ['denied','badsig','noscope']){await log(n,await X({op:'gptLogin'}));await nap(1500);if(n==='noscope')await log('GOI KHI CHUA CHO PHEP',await X({op:'gptModels'}))}
const D=X({op:'gptLogin'});await log('BAM 2 LAN',await X({op:'gptLogin'}));await log('OK',await D);await nap(1500);
await log('MODELS',await X({op:'gptModels'}));
for(const m of ['tot','plan','limit','dut','hong','ban'])await log(m,await X({op:'gptAsk',model:m,text:'Viết bài thử'}));
await log('badstate',await X({op:'gptLogin'}));await nap(1500);
await log('SONG SONG',await Promise.all([1,2,3].map(()=>X({op:'gptAsk',model:'tot',text:'a'}))).then(r=>r.map(x=>x.text?'ok':x)));
XV.openWrite();await nap(1500);await log('BANG',(document.querySelector('#pb').innerText||'').slice(-260));
await log('PBSET',await X({op:'pbSet',text:'abc'}));
const AU=async n=>{const a=XV.AC(),b=a.createBuffer(1,a.sampleRate*4,a.sampleRate),d=b.getChannelData(0);for(let i=0;i<d.length;i++)d[i]=Math.sin(i/20)*.2;XV.vb.start('t',{buf:b},0,4,0);const t0=XV.vb.currentTime;await nap(700);const r={bo:a.state,giong:[t0,XV.vb.currentTime],keu:!XV.vb.paused,cung:XV.vb.cx===XV.AC()};await log(n,r)};
await AU('TRUOC KHI ROI APP');let seen=0;document.addEventListener('visibilitychange',()=>log('VIS',document.hidden));await log('DOI NEN');for(let i=0;i<90&&!seen;i++){await nap(1000);if(document.hidden)seen=1}for(let i=0;i<60&&document.hidden;i++)await nap(1000);await nap(2500);await log('SUA',await XV.healAudio());await AU('SAU KHI QUAY LAI');
await log('END')}catch(e){await log('HONG',String(e&&e.message||e))}})();
