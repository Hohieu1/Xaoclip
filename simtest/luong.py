# tom tat cac luong cua app: moi hang doi xc.* va cac luong giai ma dang nam o dau
import re,sys,collections
T=open(sys.argv[1],errors='replace').read().split('\n'); D=collections.OrderedDict(); cur=None
for l in T:
    m=re.match(r'\s+(\d+) Thread_(\S+)\s*(.*)',l)
    if m: cur=m.group(3).strip() or 'Thread'; q=re.search(r'DispatchQueue_\d+: (\S+)',cur); cur=q.group(1) if q else cur; cur=cur+' #'+m.group(2)[-4:]; D[cur]=[int(m.group(1)),[]]; continue
    if l.startswith('Total number') or l.startswith('Binary Images'): break
    if cur is None: continue
    m=re.match(r'^([\s+!:|]*)(\d+) (.+?)  \(in ([^)]+)\)',l)
    if m: D[cur][1].append((len(m.group(1)),int(m.group(2)),m.group(3)[:60],m.group(4)[:26]))
for k,(n,L) in D.items():
    # di theo nhanh nang nhat
    P=[]; i=0; d=-1; lo=0
    while i<len(L):
        dm=min((x[0] for x in L[i:] if x[0]>d),default=None)
        if dm is None: break
        if L[i][0]<=d: break
        B=[]; j=i
        while j<len(L) and L[j][0]>d:
            if L[j][0]==dm or (not B): B.append((L[j][1],j))
            j+=1
        c,j=max(B); P.append((L[j][1],L[j][2],L[j][3])); d=L[j][0]; i=j+1; lo+=1
        if lo>70: break
    s=' < '.join(f'{b}' for a,b,c in P[::-1][:9]); hot=k.startswith('xc.') or re.search(r'decod|VT|H264|media|figreader|FigAsset|nx\.|avf|cm',k+s,re.I)
    if hot and not re.match(r'(mach_msg2_trap|__workq_kernreturn|__psynch_cvwait|semaphore_wait_trap)( <|$)',s) or k.startswith('xc.'): print('  ',n,k,'|',s[:420])
