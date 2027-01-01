"""Offline signal selection and conversion checks for BMW E/F candidate profiles."""
import hashlib
import json
import math
import os
import re
import sys
from concurrent.futures import ThreadPoolExecutor
from series_ef import BASE, ROOT, Bench, catalog, prg
from prepare_reference import REVISION
from kwp_catalog import SIGNALS
from diag_catalog import LABELS
sys.path.insert(0,os.environ.get('N57_PRG_TOOLS') or str(ROOT.parent/'cic-bmw-diagnostics/tools'))
from prg import tables

NAMES=[
 'MOTORDREHZAHL NMOT NMOT_W_MW','KUEHLMITTELTEMPERATUR TCO_MES TMOT',
 'OELTEMPERATUR MOTOROEL_TEMPERATUR','LADEDRUCK_IST LADEDRUCK ABSOLUTDRUCK_SAUGROHR',
 'UMGEBUNGSDRUCK ATMOSPHAERENDRUCK','MOTORMOMENT_AKTUELL TQI_AV MKIST',
 'LADEDRUCK_SOLL','RAILDRUCK_IST RAILDRUCK','RAILDRUCK_SOLL',
 'ANSAUGLUFTTEMPERATUR AN_LUFTTEMPERATUR TIA TANS',
 'LMM_MASSE MAF_KGH_MES_BAS_1 MAF_KGH_MES_BAS MSHFM','EINSPRITZMENGE_AKTUELL',
 'ABGASTEMPERATUR_KAT ABGASTEMPERATUR_VOR_OXIDATIONSKATALYSATOR',
 'ABGASTEMPERATUR_CSF ABGASTEMPERATUR_VOR_PARTIKELFILTER',
 'DIFFERENZDRUCK_CSF DIFFERENZDRUCK_UEBER_PARTIKELFILTER',
 'RUSSMASSE_IM_PARTIKELFILTER','OELASCHENMASSE','REGENERATION_LAEUFT',
 'REGENERATION_FAHRSTRECKE FAHRSTRECKE_SEIT_LETZTER_REGENERATION',
 'PEDALWERT FAHRPEDALWERT WPED']+['']*6+[
 # Petrol (26..31): ignition, lambda per bank, throttle, wastegate, low-pressure fuel.
 'ZUENDWINKEL_ZYL1 ZUENDZEITPUNKT_ZYL1 ZUENDWINKEL ZUENDWINKEL_IST',
 'LAMBDA_BANK1 LAMBDA_ISTWERT_GRUPPE1 LAMBDA_ISTWERT_BANK1 LAMBDA_IST_BANK1',
 'LAMBDA_BANK2 LAMBDA_ISTWERT_GRUPPE2 LAMBDA_ISTWERT_BANK2 LAMBDA_IST_BANK2',
 'DROSSELKLAPPENWINKEL AKTUELLER_DK_WINKEL DROSSELKLAPPE_IST',
 'WASTEGATE_1_PWM WASTEGATE_PWM WASTEGATE_1_TASTVERHAELTNIS',
 'KRAFTSTOFF_NIEDERDRUCK KRAFTSTOFFDRUCK_NIEDERDRUCK NIEDERDRUCK']
PETROL=range(26,32)
BATTERY=36
# The voltage the ECU works with; some petrol DMEs only have the one of its own converter.
BATTERY_RESULTS=('STAT_UBATT_WERT','STAT_UBATT_AD_WANDLER_WERT')
# Diesel: lambda measured by the sensor before the particulate filter (issue 50), shown as bank 1.
LAMBDA=27
DIESEL_LAMBDA=('STAT_LAMBDA0_WERT','STAT_LAMBDA_WERT')
RESULTS={'STAT_'+key+'_WERT':i for i,n in enumerate(NAMES) for key in n.split()}
RESULTS.update({r:s for s,j,r,_ in SIGNALS})
RESULTS.update({'STAT_UBATT_WERT':BATTERY,'STAT_UB_WERT':BATTERY}) # the second one, in STATUS_MESSWERTE of the older petrol DMEs
LABEL_MAP={l.upper():i for i,l in enumerate(LABELS) if i!=17}
LABEL_MAP.update({'FBC_QDVTCYLPHYS_01_'+str(i):20+i for i in range(6)})
# EDC16 (DDE6, M57N2): smooth-running (FBC) quantity correction per physical cylinder.
LABEL_MAP.update({'INJVLV_QFBCCYL[%d]'%i:20+i for i in range(6)})
LABEL_MAP.update({'INJVLV_QFBCCYL%d'%(i+1):20+i for i in range(6)}) # DDE5 (M47, M57)
# 43 current and 44 load of the alternator. 45 to 53: where the valves of a diesel are and where they should be, as the DDE
# names them: EGR, throttle, swirl flaps, turbo; and the exhaust gas after the EGR cooler.
VALVES={'EGRVLV_RSENS':45,'EGRVLV_R':46,'THRVLV_RSENS':47,'THRVLV_R':48,'VSWVLV_RSENS':49,'VSWVLV_R':50,'TRBCH_RACT':51,'TRBCH_R':52,
        'AIR_TEGRCLRDS':53}
LABEL_MAP.update(VALVES)
LABEL_MAP.update({'PFLT_LSNCERGNU16_MP':18}) # DDE6
RESULTS.update({'STAT_'+k+'_WERT':43 for k in ('GENERATOR_STROM','GENERATORSTROM','GENERATORSTROM_IBS')})
RESULTS.update({'STAT_'+k+'_WERT':44 for k in ('GENERATORLAST','AUSLASTUNGSGRAD_GENERATOR')})
# CSV export only (34, 35): filtered and uncorrected DPF pressure drop, to compare with ISTA.
# Values taken by their number in BMW's table, whatever the names above would find: {signal: number}. The first rule that
# has the signal counts. 3 intake pressure, 5 torque, 6 target boost, 7/8 rail, 26 ignition, 27/28 lambda, 29 throttle,
# 30 wastegate, 31 low fuel pressure, 36-39 battery, 40 oil pressure, 41 friction, 42 number of cylinders.
#  - N54, N53, N74, N63, S63: 'PS_IST', pressure after the throttle over the whole range. The sensor in the manifold (4202)
#    ends at 1.2 bar and the one read before (4205) is below the atmosphere at any load (issue 40).
#  - Without a turbo: the sensor in the manifold. 4205 is a pressure difference there (N45, N46) or nothing.
#  - M engines (S65, S85): all of theirs are at 58xx to 5Fxx.
KWP_BOSCH={6:'5AB0',7:'5A2F',8:'5837',19:'480B',30:'5AAB',31:'5A2E',37:'5852',38:'589F',39:'4613',40:'5A25'}
UDS_BOSCH={6:'4AB0',7:'58EF',8:'5837',19:'480B',30:'4AAB',31:'58F3',37:'5852',38:'589F',39:'4613',40:'586F'}
MSD85={3:'4815',6:'5AB0',7:'481A',8:'4840',19:'480B',29:'4820',30:'5AAB',31:'5A2E',38:'58AC',40:'586F'}
M_GMBH={1:'5802',3:'5C76',5:'5817',10:'5804',19:'5FC1',26:'5F5F',27:'5827',28:'5828',29:'5840',31:'5809',37:'5C80',38:'5C81',39:'5C6A'}
FRICTION={41:'58CC'} # TQI_AV still holds the friction of the engine: the reader takes it off
PICK=[
 ('MSD80(N43)?|MSD85.*|MSD87.*|MSV[789]0|MSS70',FRICTION),
 ('D72N47A0|D73N57E0|D83BX7C0',{42:'5956'}), # with four or six cylinders
 ('MSD80',{3:'5A2D',19:'480B',40:'5A25'}),
 ('MSD80N43',{3:'4202',4:'4201',19:'480B',40:'5A25'}),
 ('MSV70',{3:'4202',19:'480B'}),
 ('MSV80',{3:'4202',19:'480B',40:'5A25'}),
 ('MSV90',{19:'480B',38:'58A0',40:'4A25'}),
 ('MSS70',{3:'580B',19:'480B',26:'5A49',27:'5A50',28:'5A51'}),
 ('MSD87',{3:'4A2D',6:'4AB0',7:'4A2F',19:'480B',30:'4AAB',31:'4A2E',38:'58A0',40:'4A25'}),
 ('MSD87_[LR]0',{3:'4A2D',6:'4AB0',7:'4A2F',8:'4840',19:'480B',29:'5858',30:'4AAB',31:'4A2E',38:'58A0'}),
 ('MSD85Y?',MSD85),
 ('MSD85Y?L6',{**{k:v for k,v in MSD85.items() if k not in (6,40)},30:'4AAB',31:'4A2E'}),
 ('MEV17N46|ME17N45',{3:'4202',4:'4201',19:'480B'}),
 ('MEVD174K|MEVD176K|MEVD17KW',KWP_BOSCH),
 ('MEVD172Y?|MEVD172[45]|N55_ALP|N63TU_[LR]0|S63TU_[LR]0|S55',UDS_BOSCH),
 ('DME_BX8|DME8FF_[LR]',{**UDS_BOSCH,5:'5891',10:'5812',30:'5927',37:'4606',39:None}),
 ('DME_BX8',{36:'460A 460C'}),
 ('N73H_[LR]0',{36:'5815'}),
 ('MSS60',{**M_GMBH,29:'580F'}),
 ('MS_S65.*',M_GMBH),
 # Diesel. 20: the same item as cylinders 2 to 6, not the short copy.
 ('D73N57C0',{20:'14B4'}),
 ('D50M57E0',{37:'00B4',38:'00B3'}),
 ('D6.*',{37:'00F2',38:'00FE'}),
 ('D72N47B0|D73N47A0|D73N57D0',{40:'0A8F'}),
 ('D7[0-3]N.*(?<!57A0)(?<!57E0)(?<!72N47A0)',{37:'01B2',38:'01B8',39:'01AF'}),
 ('D72N47A0|D73N57E0',{40:'4B5E'}),
 ('D7[05]BX7A0|D83BX7C0',{40:'42B9'}),
 ('D70BX7A0|D72N47A0|D73N57[AE]0|D75BX7A0|D83BX7C0',{37:'4286',38:'428C',39:'4283'}),
]
# No turbo in the N43: its files have the values of the N54 (6 target boost, 30 wastegate), which mean nothing there.
DROP={'MSD80N43':(6,30)}
def picks(ecu):
    out={}
    for pattern,values in PICK:
        if re.fullmatch(pattern,ecu):
            for sig,number in values.items():out.setdefault(sig,number)
    return {sig:number.split() for sig,number in out.items() if number}
# Older petrol engines have no table: jobs that read (service 22) and what they give.
PETROL_JOBS=[
 ('STATUS_MESSWERTE',{'STAT_ZWOUT_WERT':26,'STAT_WDKBA_WERT':29}),
 ('STATUS_GEMISCH',{'STAT_LAMSONI_WERT':27,'STAT_LAMSONI2_WERT':28}),
 ('STATUS_FASTA2',{'STAT_WPED_WERT':19}),
 ('STATUS_MESSWERTE_IBS',{'STAT_IBATT_IBS_WERT':37,'STAT_I_BATT_WERT':37,'STAT_TBATT_IBS_WERT':38,'STAT_T_BATT_WERT':38}),
 ('STATUS_MESSWERTE_GEN',{'STAT_UFGEN_WERT':39}),
 ('STATUS_MESSWERTE_DI',{'STAT_PRIST_WERT':7,'STAT_PRSOLL_WERT':8})]
EXPORT_ONLY={'EXH_PFLTPPFLTDIFF':34,'EXH_PPFLTDIFF':35}
LABEL_MAP.update(EXPORT_ONLY)
# Per ECU: results of a job that is read anyway. Ignition and throttle of the N62 TU (issue 11).
# Its oil temperature is only in STATUS_MESSWERTE_OEL, which needs service 30: not read.
# The N52 of the F series has no turbo: 4205 (before the throttle) stays blank, 4202 is its manifold sensor (issue 21).
# On the N54 of the F series 4205 gave wrong values in a car, below the atmosphere and out of range on throttle (issue 40).
EXTRA={'N62_TUE2':{'STAT_ZWOUT_WERT':26,'STAT_WDKBA_WERT':29},'MSV90':{'STAT_SAUGROHRDRUCK_WERT':3},
       'MSD87':{'STAT_SAUGROHRDRUCK_WERT':3}}
WIDTH={'char':1,'int':2,'integer':2,'long':4,'byte':1,'word':2}
OUT=BASE/'profiles'
def factor(sig,unit):
    u=unit.lower().replace(' ','').replace('°','')
    if sig==0 and u in ('rpm','1/min','min-1','u/min'):return 1
    if sig in (1,2,9,12,13) and u in ('degc','c','gradc'):return 1
    if sig in (3,4,6,14,34,35):return {'hpa':1,'mbar':1,'bar':1000,'kpa':10}.get(u)
    if sig==5 and u=='nm':return 1
    if sig in (7,8):return {'bar':1,'hpa':.001,'mpa':10,'kpa':.01}.get(u)
    if sig==10:return {'kg/h':1/3.6,'g/s':1}.get(u)
    if (sig==11 or sig>=20) and u in ('mg/hub','mg/cyc','mg/stk','mg/str','mg/stroke','mg'):return 1
    if sig in (15,16) and u=='g':return 1
    if sig==18:return {'m':.001,'km':1}.get(u)
    if sig==19 and u in ('%','%ped'):return 1
    if sig==26 and u in ('crk','kw','grdkw','gradkw','grad','deg','kwvot'):return 1
    if sig in (27,28) and u in ('-','','lambda'):return 1
    if sig==29:return {'%':1,'%dk':1,'tps':100/90,'dk':100/90,'grad':100/90,'deg':100/90}.get(u) # degrees: fully open is about 90
    if sig==30 and u=='%':return 1
    if sig==BATTERY:return {'v':1,'volt':1,'mv':.001}.get(u)
    # BMW counts the current that leaves the battery: the scale goes from -200 A to over 1000 A, which only the starter takes.
    if sig==37:return {'a':-1,'-':-1}.get(u)
    if sig==38 and u in ('degc','c','gradc'):return 1
    if sig==39 and u=='v':return 1
    if sig==41 and u=='nm':return 1
    if sig==42 and u in ('','-'):return 1
    if sig==43:return {'a':1,'0':1,'-':1,'':1}.get(u)
    if 44<=sig<=52 and u=='%':return 1
    if sig==53 and u in ('degc','c','gradc'):return 1
    if sig==40:return {'hpa':.001,'kpa':.01}.get(u)
    if sig==31:return {'hpa':.001,'mbar':.001,'bar':1,'kpa':.01}.get(u)

def read_spec(d,target,uds):
    seq=[x for x in d.get('exchanges',[]) if x['request'] not in ('1A80','22F150')]
    seq=seq[:1]+[b for a,b in zip(seq,seq[1:]) if a['request']!=b['request']] # some ask again for each value
    if not seq or any(x['target']!=target for x in seq):return
    q=[x['request'] for x in seq]
    if len(q)==1 and (re.fullmatch('22....',q[0]) and q[0]!='22F303' or
                        not uds and re.fullmatch('2C10(....)+',q[0])):
        return tuple(q)
    if len(q)==3:
        if uds and q[0]=='2C03F303' and re.fullmatch('2C01F303(....010[1-4])+',q[1]) and q[2]=='22F303':return tuple(q)
        if not uds and q[0]=='2CF004' and re.fullmatch('2CF002010[124]....01',q[1]) and q[2]=='21F0':return tuple(q)

def prefix(q):
    if q.startswith('22'):return '62'+q[2:]
    if q=='21F0':return '61F0'
    return '6C10'

# Choose physically plausible test inputs in the monitor's display units.
TYPICAL=[1800,85,90,1200,1000,150,1300,400,450,35,25,20,350,300,30,12,10,1,70,25]+[0.5]*6+[12,1.0,1.0,20,40,5]+[0,0,30,30,14,-10,30,14,4,-40,4]+[60,45]+[30]*8+[120]  # 32,33 derived; 34,35 export-only DPF

def fit(call,key,n,sig,factor):
    def get(data):
        x=call(bytes(data)).get(key)
        if not isinstance(x,(int,float)) or not math.isfinite(x):raise ValueError()
        return x
    zero=get(bytes(n))
    changes={}
    for i in range(n):
        v=bytearray(n)
        for marker in (16,1,2):
            v[i]=marker
            try:
                diff=(get(v)-zero)/marker
                break
            except ValueError:continue
        else:raise ValueError()
        if diff:changes[i]=diff
    if not changes:raise ValueError()
    pos=min(changes);w=len(changes)
    if w not in (1,2,4) or max(changes)!=pos+w-1:raise ValueError()
    little=abs(changes[pos])<abs(changes[pos+w-1])
    order='little' if little else 'big'
    def at(raw):
        b=bytearray(n);b[pos:pos+w]=raw.to_bytes(w,order)
        return get(b)
    high=1<<(8*w-1)
    signed=at(high)<at(high-1)
    scale=(at(high//2)-at(high//4))/(high//4)
    if not scale:raise ValueError()
    add=at(high//4)-scale*(high//4)
    samples=[]
    # Some DME jobs reject RPM above the engine range.
    probes=[0,1,high//3,high-1,high,high+high//3,2*high-1]
    if key=='STAT_NMOT_W_MW_WERT' and w==2 and scale==0.25 and not signed:
        probes=[0,1,3200,12000,24000,32767,32768]
    typical=round((TYPICAL[sig]/factor-add)/scale)
    if (-high if signed else 0)<=typical<(high if signed else high*2):
        probes.append(typical%(high*2))
    for raw in probes:
        x=at(raw)
        if not math.isclose(x,(raw-2*high if signed and raw>=high else raw)*scale+add,rel_tol=1e-5,abs_tol=1e-4):raise ValueError()
        samples.append([raw,x])
    return pos,w,int(little),int(signed),scale,add,samples

def generate(item):
    ecu,rows=item
    path=prg(ecu)
    if not path:
        return dict(ecu=ecu,state='missing PRG',identifiers=rows)
    target=int(rows[0]['address'],16);uds=rows[0]['protocol']=='UDS'
    assert all(int(r['address'],16)==target and (r['protocol']=='UDS')==uds for r in rows)
    diesel=all('diesel' in r['name'].lower() for r in rows)
    b=Bench(path)
    signals={};jobs={}
    # A single SGBD can serve both four- and six-cylinder applications.
    # These two are in cars with either (issue 58): src/engine.h and the number of cylinders (42) decide in the car.
    four=ecu not in ('D72N47A0','D73N57E0') and any('4 Zylinder' in r['name'] or 'N47' in r['name'] for r in rows)
    chosen=picks(ecu)
    def probe(job,arg,n,desired=None,extra={}):
        cache={}
        def data(payload):
            if payload not in cache:
                d=b.run(job,arg,payload)
                rec={k.upper():v for r in d.get('results',[]) for k,v in r.items()}
                cache[payload]=(read_spec(d,target,uds),rec)
            return cache[payload]
        seq,rec=data(bytes(n))
        if not seq or rec.get('JOB_STATUS')!='OKAY':return
        def call(payload):
            code,values=data(payload)
            if seq!=code or values.get('JOB_STATUS')!='OKAY':raise ValueError()
            return values
        for key in rec:
            if not key.endswith('_WERT'):continue
            sig=RESULTS.get(key,EXTRA.get(ecu,{}).get(key,extra.get(key)))
            if sig in chosen and not desired or sig in DROP.get(ecu,()):continue
            if desired and desired[0]==key:sig=desired[1]
            if sig is None or sig in signals or (not diesel and (12<=sig<=18 or sig in (34,35))) or (diesel and sig in PETROL and not (desired and desired[0]==key)):continue
            if four and sig in (24,25):continue
            if sig==17:
                try:
                    def bit_value(i):
                        buf=bytearray(n)
                        buf[i//8]=1<<(i%8)
                        return call(bytes(buf))[key]
                    bits=[i for i in range(8*n) if bit_value(i)]
                    if len(bits)!=1 or rec[key]!=0 or bit_value(bits[0])!=1:continue
                    byte,bit=divmod(bits[0],8)
                    mask=1<<bit
                    for example in [0,mask,255-mask,255]:
                        buf=bytearray(n);buf[byte]=example
                        if call(bytes(buf))[key]!=int(bool(example&mask)):raise ValueError()
                except ValueError:continue
                idx=jobs.setdefault(seq,(len(jobs),job))[0]
                offset=byte+len(prefix(seq[-1]))//2
                signals[sig]=dict(job=idx,key=key,unit='boolean',argument=arg,samples=[0,1],
                                  line=f'bit 17 {idx} {offset} 1 {mask:02x}')
                continue
            unit=rec.get(key[:-4]+'EINH','')
            f=factor(sig,unit)
            if f is None:continue
            try:pos,w,little,signed,m,a,samples=fit(call,key,n,sig,f)
            except ValueError:continue
            idx=jobs.setdefault(seq,(len(jobs),job))[0]
            offset=pos+len(prefix(seq[-1]))//2
            signals[sig]=dict(job=idx,key=key,unit=unit,argument=arg,samples=samples,factor=f,
                line=f'value {sig} {idx} {offset} {w} {little} {signed} {m*f:.15g} {a*f:.15g}')
    try:
        available={r.get('JOBNAME') for r in b.run('_JOBS')['results']}
        rows_of=[r for name,tab in tables(path,{'SG_FUNKTIONEN' if uds else 'MESSWERTETAB'}) for r in tab]
        # Diesel: 'Toel' is the oil temperature the DDE sends on the bus, so the one the instrument cluster shows.
        # The other oil values are the level sensor's or a sensor many engines do not have (issues 28 and 33).
        bus_oil=next((r for r in rows_of if diesel and r.get('RESULTNAME','').upper()=='STAT_TOEL_WERT'),None)
        by_id={}
        for r in rows_of:by_id.setdefault(r.get('ID','')[2:].upper(),r)
        def table_read(r,sig):
            label=r.get('LABEL','')
            width=WIDTH.get(r.get('DATENTYP','-').split()[-1].lower())
            if not width:return
            job='STATUS_LESEN' if uds else 'STATUS_MESSWERTBLOCK_LESEN'
            arg='LABEL;'+label if uds else 'JA;'+r['ARG']
            if uds and job not in available and 'STATUS_BLOCK_LESEN' in available:
                # Bosch UDS DMEs (MSD87, MEVD17, N55/S55): dynamic block F303 by table argument.
                job,arg='STATUS_BLOCK_LESEN','3;JA;ARG;'+r['ARG']
            if job in available:probe(job,arg,width,(r.get('RESULTNAME','').upper(),sig))
        if 'STATUS_MESSWERTE' in available:probe('STATUS_MESSWERTE','',32)
        for sig,numbers in chosen.items():
            for number in numbers:
                if number in by_id and sig not in signals:table_read(by_id[number],sig)
        for sig,job,_,_ in SIGNALS:
            if sig==2 and bus_oil:table_read(bus_oil,2)
            if job in available and sig not in signals and (diesel or sig<12):
                probe(job,'',14 if job=='STATUS_REGENERATION_CSF' else 16)
        if 'STATUS_PEDALWERTGEBER' in available:probe('STATUS_PEDALWERTGEBER','',32)
        for r in rows_of:
            label=r.get('LABEL','')
            key=r.get('RESULTNAME','').upper()
            sig=RESULTS.get(key,EXTRA.get(ecu,{}).get(key,LABEL_MAP.get(label.upper())))
            if sig is None or sig==BATTERY or sig in signals or (not diesel and 12<=sig<=18) or (diesel and sig in PETROL):continue
            if four and sig in (24,25):continue
            table_read(r,sig)
        flag=next((r for r in rows_of if diesel and r.get('LABEL','').upper()=='EGT_ST'),None)
        if flag and 17 not in signals and 'STATUS_REGENERATION_CSF' in available:
            # DDE6: one number tells the kind of operation, and for BMW's job anything above 1 is a regeneration. The sign
            # bit is not one of the bits. The job gets the same bytes here for each of the things it asks for.
            def running(raw):
                rec={k.upper():v for r in b.run('STATUS_REGENERATION_CSF','',raw.to_bytes(2,'big')+bytes(14))['results'] for k,v in r.items()}
                assert rec['STAT_REGENERATION_LAEUFT_INFO']=='EGT_st' and rec['JOB_STATUS']=='OKAY'
                return int(rec['STAT_REGENERATION_LAEUFT_WERT'])
            bits=sum(1<<i for i in range(16) if running(1<<i));number=flag['ID'][2:].upper();seq=('2C10'+number,)
            assert bits==0x7ffe and all(running(v)==(v>1) for v in (0,1,2,3,0x100,0x4001,0x7fff))
            assert seq[0] in [x['request'] for x in b.run('STATUS_REGENERATION_CSF')['exchanges']]
            idx=jobs.setdefault(seq,(len(jobs),'STATUS_REGENERATION_CSF'))[0]
            signals[17]=dict(job=idx,key='STAT_REGENERATION_LAEUFT_WERT',unit='boolean',argument='',samples=[0,1],line=f'bit 17 {idx} 2 2 {bits:04x}')
        for name in BATTERY_RESULTS:
            for r in rows_of:
                if BATTERY not in signals and r.get('RESULTNAME','').upper()==name:table_read(r,BATTERY)
        for name in DIESEL_LAMBDA:
            for r in rows_of:
                if diesel and LAMBDA not in signals and r.get('RESULTNAME','').upper()==name:table_read(r,LAMBDA)
        if BATTERY not in signals and 'STATUS_UBATT' in available:probe('STATUS_UBATT','',32)
        if 41 in chosen and 41 not in signals and '58CC' in by_id and signals.get(5,{}).get('key')=='STAT_MOTORMOMENT_AKTUELL_WERT':
            # In the table with its number, but without the name the job takes: asked for as the torque next to it is.
            t=by_id['58CC'];like=signals[5];seq=next(q for q,(idx,_) in jobs.items() if idx==like['job'])
            assert (t['DATENTYP'],t['MUL'],t['DIV'],t['ADD'])==('signed char','8,0','1','0,0') and like['line'].endswith(' 1 0 1 8 0') and '58D1' in seq[1]
            own=tuple(q.replace('58D1','58CC') for q in seq);idx=jobs.setdefault(own,(len(jobs),'STATUS_MESSWERTBLOCK_LESEN'))[0]
            signals[41]=dict(job=idx,key='STAT_0X58CC_WERT',unit='Nm',argument='58CC',samples=[[raw,(raw-256 if raw>127 else raw)*8.0] for raw in (0,1,5,251,255)],factor=1,
                             line=re.sub(r'^value 5 \d+',f'value 41 {idx}',like['line']))
        for sig in chosen:
            if sig not in signals:print(ecu,'has no',sig,chosen[sig],flush=True)
        if not diesel and not rows_of:
            for job,results in PETROL_JOBS:
                if job in available:probe(job,'',64,extra=results)
    finally:b.close()
    lines=['N57PROFILE '+('2' if uds else '3'),'name '+ecu,'target %02X'%target,
           'tester '+('F4' if uds else 'F7'),'verified 0','evidence offline-bench-only',
           'provenance '+hashlib.sha256(path.read_bytes()).hexdigest(),'reference '+REVISION]
    for seq,(idx,job) in jobs.items():
        lines.append(f'job {idx} {job} {seq[-1]} {prefix(seq[-1])}')
        for step in seq[:-1]:lines.append(f'step {idx} {step} 6C{step[2:8]}')
        lines.extend(v['line'] for v in signals.values() if v['job']==idx)
    if signals:(OUT/(ecu+'.profile')).write_text('\n'.join(lines)+'\n',encoding='ascii')
    print(ecu,len(signals),flush=True)
    return dict(ecu=ecu,state='candidate' if signals else 'no compatible signal',identifiers=rows,signals=signals)
if __name__=='__main__':
    OUT.mkdir(exist_ok=True,parents=True)
    with ThreadPoolExecutor(4) as pool:
        result=list(pool.map(generate,catalog().items()))
    (BASE/'coverage.json').write_text(json.dumps(result,indent=2),encoding='utf8')
