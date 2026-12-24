import json,time,base64,threading,sys,urllib.parse as U
from http.server import BaseHTTPRequestHandler,ThreadingHTTPServer
from cryptography.hazmat.primitives.asymmetric import rsa,padding
from cryptography.hazmat.primitives import hashes
import hashlib
K=rsa.generate_private_key(public_exponent=65537,key_size=2048); K2=rsa.generate_private_key(public_exponent=65537,key_size=2048)
b=lambda d:base64.urlsafe_b64encode(d).rstrip(b'=').decode()
def i2(n): return b(n.to_bytes((n.bit_length()+7)//8,'big'))
P={'n':0,'mode':'ok','ref':0,'codes':{},'rt':0,'valid':set()}
def jwt(c,key): h=b(json.dumps({'alg':'RS256','kid':'k1'}).encode())+'.'+b(json.dumps(c).encode()); return h+'.'+b(key.sign(h.encode(),padding.PKCS1v15(),hashes.SHA256()))
class H(BaseHTTPRequestHandler):
    def log_message(s,*a): pass
    def out(s,c,d,ct='application/json',hd={}):
        d=d if isinstance(d,bytes) else (d if isinstance(d,str) else json.dumps(d)).encode(); s.send_response(c); s.send_header('Content-Type',ct); s.send_header('Content-Length',str(len(d))); [s.send_header(k,v) for k,v in hd.items()]; s.end_headers(); s.wfile.write(d)
    def do_GET(s):
        u=U.urlparse(s.path); q=dict(U.parse_qsl(u.query)); print('GET',u.path,sorted(q)[:20],q.get('client_id'),q.get('ext_agent_host_id'),P['mode'],flush=True)
        if u.path=='/api/accounts/authorize':
            P['n']+=1; P['mode']={1:'denied',2:'badsig',3:'free',4:'block',5:'block',6:'free',7:'ok',8:'noscope',9:'badstate'}.get(P['n'],'ok'); print('AUTH',P['n'],P['mode'],q.get('client_id'),'hint' if 'agent_name_hint' in q else '-','idhint' if 'id_token_hint' in q else '-',q['redirect_uri'],flush=True)
            if P['mode']=='block': return s.out(200,'<meta http-equiv="refresh" content="1;url=xaoclip-login://xong"><h1>A required permission is unavailable</h1>','text/html')
            r={'state':q['state'],'client_id':'oaiapp_test'}
            if P['mode']=='denied': r={'state':q['state'],'error':'access_denied'}
            else: c='code%d'%P['n']; P['codes'][c]=dict(q,_m=P['mode']); r['code']=c
            if P['mode']=='badstate': r['state']='sai'
            return s.out(302,b'',hd={'Location':q['redirect_uri']+'?'+U.urlencode(r)})
        if u.path=='/.well-known/jwks.json': n=K.public_key().public_numbers(); return s.out(200,{'keys':[{'kty':'RSA','kid':'k1','alg':'RS256','n':i2(n.n),'e':i2(n.e)}]})
        if u.path=='/.well-known/openid-configuration': return s.out(200,{'revocation_endpoint':'http://127.0.0.1:8099/revoke'})
        if u.path=='/v1/models':
            if s.headers.get('Authorization','')[7:] not in P['valid']: return s.out(401,{'detail':'bad'})
            return s.out(200,{'models':[{'slug':'an','display_name':'An','visibility':'hide'}]+[{'slug':m,'display_name':m.upper(),'visibility':'list'} for m in ('tot','plan','limit','dut','hong','ban')]})
        s.out(404,{})
    def do_POST(s):
        d=s.rfile.read(int(s.headers.get('Content-Length',0))); a=s.headers.get('Authorization','')[7:]
        if s.path=='/api/accounts/oauth/token':
            q=dict(U.parse_qsl(d.decode())); print('TOKEN',{k:(v if k in('grant_type','client_id','resource','redirect_uri') else '.') for k,v in q.items()},flush=True)
            P['rt']+=1; at='at%d'%P['rt']; r={'access_token':at,'refresh_token':'rt%d'%P['rt'],'expires_in':600,'token_type':'Bearer','scope':'openid profile email offline_access resource.invoke chatgpt.tokens.use.direct'}
            if q['grant_type']=='authorization_code':
                o=P['codes'].pop(q['code'],None)
                if o and o['_m']=='free': return s.out(400,{'error':'invalid_grant'})
                if not o or b(hashlib.sha256(q['code_verifier'].encode()).digest())!=o['code_challenge'] or o['redirect_uri']!=q['redirect_uri']: return s.out(400,{'error':'invalid_grant'})
                r['id_token']=jwt({'iss':'https://auth.openai.com','aud':'oaiapp_test','sub':'u1','exp':time.time()+600,'nonce':o['nonce'],'email':'thu@example.com','name':'Thử'},K2 if P['mode']=='badsig' else K)
                if P['mode']=='noscope': r['scope']='openid profile email'
                if P['mode']=='ok': r['expires_in']=60
            else:
                P['ref']+=1; print('REFRESH',P['ref'],q['refresh_token'],flush=True)
                if P['ref']==3: return s.out(400,{'error':'refresh_token_reused'})
            P['cur']=r['refresh_token']; 
            if P['ref']!=1 or q['grant_type']!='refresh_token': P['valid'].add(at)
            return s.out(200,r)
        if s.path=='/revoke': print('REVOKE',d.decode().split('&')[1:],flush=True); return s.out(200,{})
        if s.path=='/v1/responses':
            if a not in P['valid']: return s.out(401,{'error':{'code':'subscription_sharing_invalid_user','message':'x'}})
            j=json.loads(d); m=j['model']; print('ASK',m,j['store'],j['stream'],len(j['input'][0]['content']),flush=True)
            if m=='plan': return s.out(403,{'error':{'code':'subscription_sharing_user_not_eligible','message':'x'}})
            if m=='limit': return s.out(429,{'error':{'code':'subscription_sharing_usage_limit_exceeded','message':'x'}})
            if m=='ban': return s.out(503,{'error':{'code':'subscription_sharing_usage_unavailable','message':'x'}})
            if m=='reset': P['valid'].clear(); return s.out(200,{})
            T=['[MỞ ĐẦU]\n1. Hồ đục','? Có cách nè.\n[BÀI]\nĐây là câu một của bài này.\nĐây là câu hai dài hơn một chút nha.\n[HẾT]']
            ev=[{'type':'response.created'}]+[{'type':'response.output_text.delta','delta':t} for t in T]+([] if m=='dut' else [{'type':'response.failed','response':{'error':{'code':'subscription_sharing_usage_limit_exceeded'}}}] if m=='hong' else [{'type':'response.completed','response':{}}])
            return s.out(200,''.join('event: %s\ndata: %s\n\n'%(e['type'],json.dumps(e,ensure_ascii=False)) for e in ev),'text/event-stream')
        s.out(404,{})
ThreadingHTTPServer(('127.0.0.1',8099),H).serve_forever()
