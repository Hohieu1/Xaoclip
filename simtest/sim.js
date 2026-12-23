(async()=>{const X=m=>window.webkit.messageHandlers.xc.postMessage(m),LG=[];let B=0;
const log=async(...a)=>{LG.push(a.map(x=>typeof x==='string'?x:JSON.stringify(x)).join(' '));try{await X({op:'kvPut',k:'simlog'+B,v:LG.join('\n')})}catch(e){}};
try{B=+(await X({op:'kvGet',k:'simboot'})||0)}catch(e){}await X({op:'kvPut',k:'simboot',v:String(B+1)});
window.addEventListener('error',e=>log('JSERR',e.message,e.lineno));await log('BOOT',B,navigator.userAgent.slice(0,60));if(B>0){await log('MO LAI = trang web bi tat');return}
window.confirm=()=>true;const nap=t=>new Promise(r=>setTimeout(r,t));await nap(2500);
try{await log('STATE',await X({op:'korvaState'}));let t=performance.now(),last='';
const T=['Kệ hồ cá nhìn hơi luộm thuộm, che lại bằng tấm này là gọn liền nha cả nhà.','Chai 245ml dùng cho hồ 200 lít, giá chỉ 199K, giảm 50% hôm nay.','Ai nuôi cá thì nên thử, nhớ đọc kỹ hướng dẫn trước khi dùng nha!'];
for(const v of ['quynh_nhu','khanh_vy','gia_bao','thanh_phong'])for(let i=0;i<T.length;i++){t=performance.now();window.XC_T=0;let P=[];const b=await XV.ttsBuf(T[i],{voice:'korva:'+v,style:['','hype','calm'][i]},null).catch(e=>e);if(!(b instanceof AudioBuffer)){await log('LOI',v,i,String(b&&b.message||b));continue}const s=(performance.now()-t)/1000;const d=b.getChannelData(0),o=new Int16Array(d.length);let pk=0;for(let k=0;k<d.length;k++){o[k]=Math.max(-1,Math.min(1,d[k]))*32767;pk=Math.max(pk,Math.abs(d[k]))}let q='';const u=new Uint8Array(o.buffer);for(let k=0;k<u.length;k+=8192)q+=String.fromCharCode(...u.subarray(k,k+8192));await X({op:'kvPut',k:'simwav_'+v+'_'+i,v:btoa(q)});await log('DOC',v,i,'mat',s.toFixed(1),'tieng',b.duration.toFixed(1),'dinh',pk.toFixed(2),'sr',b.sampleRate)}
await log('STATE2',await X({op:'korvaState'}));
const L='Hôm nay mình kể cho cả nhà nghe về cái hồ cá nhỏ. '.repeat(12);const r=await XV.ttsBuf(L,{voice:'korva:ngoc_huyen'}).catch(e=>e);await log('CAU DAI',L.length,r instanceof AudioBuffer?r.duration:String(r&&r.message||r));
for(const [a,b] of [['giong_sai','xin chào'],['khanh_vy','😀 !!!']]){await log('SAI',a,await X({op:'korvaSay',voice:a,text:b}).then(()=>'khong bao loi',e=>String(e.message||e)))}
await X({op:'korvaDel'});await log('XOA',await X({op:'korvaState'}));await log('END')}catch(e){await log('HONG',String(e&&e.message||e))}})();
