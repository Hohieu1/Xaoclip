import struct
def rd(f):
    b=open(f,'rb').read(); w,h,n=struct.unpack('<III',b[4:16]); p=24; R=[]
    for _ in range(n):
        t,l,k=struct.unpack('<fII',b[p:p+12]); q=p+12; m=bytearray()
        e=q+l
        while q<e:
            v=b[q]>>4; r=b[q]&15; q+=1
            if r==15: r=b[q]|b[q+1]<<8; q+=2
            else: r+=1
            m+=bytes([v])*r
        p+=12+l; p=(p+3)&~3; F=struct.unpack('<%df'%k,b[p:p+4*k]); p+=4*k; R.append((t,m,F))
    return w,h,R
def iou(a,b): i=sum(1 for x,y in zip(a,b) if x>7 and y>7); u=sum(1 for x,y in zip(a,b) if x>7 or y>7); return round(i/max(1,u),3)
w,h,P=rd('segtest/ref_p.bin'); _,_,F=rd('segtest/ref_f.bin')
for n in ('person','object'):
    W,H,M=rd(f'/tmp/out/{n}.bin'); print('CMP',n,W,H,len(M),'t',[round(M[i][0],3) for i in (0,1,-1)],'do dai',len(M[10][1]),W*H)
    for i in (0,20,44):
        a=M[i][1]; b=P[i][1]; fl=b''.join(bytes(b[y*w:(y+1)*w]) for y in range(h-1,-1,-1)); print('CMP',n,i,'IoU',iou(a,b),'neu lat doc',iou(a,fl),'dien tich',round(sum(x>7 for x in a)/len(a),3),round(sum(x>7 for x in b)/len(b),3))
    a=M[20][1]
    for y in range(0,H,16): print('MAP',n,''.join(' .:-=+*#%@@@@@@@'[a[y*W+x]] for x in range(0,W,5)))
_,_,G=rd('/tmp/out/face.bin')
for i in (0,20,44): print('FACE',i,len(G[i][2])//26,'mac',[round(v,3) for v in G[i][2][:26]]); print('FACE',i,'ref',[round(v,3) for v in F[i][2]])
