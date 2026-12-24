(async()=>{const X=m=>window.webkit.messageHandlers.xc.postMessage(m),LG=[];let B=0;
const log=async(...a)=>{LG.push(a.map(x=>typeof x==='string'?x:JSON.stringify(x)).join(' '));try{await X({op:'kvPut',k:'simlog'+B,v:LG.join('\n')})}catch(e){}};
try{B=+(await X({op:'kvGet',k:'simboot'})||0)}catch(e){}await X({op:'kvPut',k:'simboot',v:String(B+1)});
window.addEventListener('error',e=>log('JSERR',e.message,e.lineno));await log('BOOT',B);window.confirm=()=>true;const nap=t=>new Promise(r=>setTimeout(r,t));await nap(3000);
try{if(B>0){await log('INFO',await X({op:'gptInfo'}));await log('ASK',await X({op:'gptAsk',model:'tot',text:'xin chào'}));await log('END');return}
await log('INFO',await X({op:'gptInfo'}));
await log('CHUA DN',await X({op:'gptModels'}));
for(const [n,x] of [['denied',{}],['badsig',{}],['FREE LAN DAU',{fresh:true}],['FREE LAN SAU',{}]]){await log(n,await X({op:'gptLogin',...x}));await nap(1800);await log(' ',await X({op:'gptInfo'}))}
const D=X({op:'gptLogin',fresh:true});await log('BAM 2 LAN',await X({op:'gptLogin'}));await log('TU THU LAI ROI DUOC',await D);await nap(1800);
await log('MODELS',await X({op:'gptModels'}));
for(const m of ['tot','plan','limit','dut','hong','ban'])await log(m,await X({op:'gptAsk',model:m,text:'Viết bài thử'}));
await log('noscope',await X({op:'gptLogin'}));await nap(1800);await log('GOI KHI CHUA CHO PHEP',await X({op:'gptModels'}));await log('badstate',await X({op:'gptLogin'}));await nap(1500);
await log('SONG SONG',await Promise.all([1,2,3].map(()=>X({op:'gptAsk',model:'tot',text:'a'}))).then(r=>r.map(x=>x.text?'ok':x)));
XV.openWrite();await nap(1500);await log('BANG',(document.querySelector('#pb').innerText||'').slice(-260));
await log('PBSET',await X({op:'pbSet',text:'abc'}));
await log('END')}catch(e){await log('HONG',String(e&&e.message||e))}})();
