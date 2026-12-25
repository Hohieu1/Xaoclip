import re,sys,collections
T=open(sys.argv[1],errors='replace').read().split('\n'); on=False; C=collections.Counter(); tot=0; seen=[]
for l in T:
    if 'Thread_' in l and re.match(r'\s+\d+ Thread_',l): on='main-thread' in l or 'com.apple.main' in l; m=re.match(r'\s+(\d+)',l); tot=int(m.group(1)) if on else tot; seen=[]; continue
    if not on: continue
    if l.startswith('Total number') or l.startswith('Binary Images'): break
    m=re.match(r'^([\s+!:|]*)(\d+) (.+?)  \(in ([^)]+)\)',l)
    if not m: continue
    d=len(m.group(1)); n=int(m.group(2)); nm=m.group(3)+' ['+m.group(4)+']'
    while seen and seen[-1][0]>=d: seen.pop()
    if not any(x[1]==nm for x in seen): C[nm]+=n
    seen.append((d,nm))
B=re.compile(r'CFRunLoop|^main |xpc_main|NSRunLoop|_xpc_|start \[dyld|__CFRUNLOOP|WTF::RunLoop|UIApplicationMain|dispatch|WKXPC|\?\?\?|llint_|vmEntry|JSC::Interpreter|JSC::call|JSC::JSObject::|runtime_call|GSEvent|ThreadTimers|ScheduledAction|JSExecState|JSCallback|EventDispatcher|EventTarget|JSC::profiledCall|JSC::JSMicro|Microtask|DOMTimer|performMicro|drainMicro|MainRunLoop')
idle=sum(n for k,n in C.items() if k.startswith('mach_msg2_trap')); R=[(n,k) for k,n in C.most_common() if not B.search(k)][:16]
print('   tong',tot,'|',' ; '.join(f"{n} {k[:96]}" for n,k in R))
