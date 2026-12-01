"""Read exact C object sizes from Clang's DWARF in Windows COFF objects."""
import re
import subprocess

def object_sizes(objdump, obj):
    text=subprocess.check_output([str(objdump),'--dwarf=info',str(obj)],text=True)
    dies={}; stack={}; current=None
    for line in text.splitlines():
        m=re.match(r'\s*<(\d+)><([0-9a-f]+)>: Abbrev Number: \d+(?: \((DW_TAG_\w+)\))?',line)
        if m:
            level,offset,tag=m.groups();level=int(level)
            current={'tag':tag,'children':[]};dies[int(offset,16)]=current
            if level-1 in stack:stack[level-1]['children'].append(current)
            stack[level]=current
            continue
        m=re.search(r'DW_AT_(\w+)\s*:\s*(.*)',line)
        if m and current is not None:current[m[1]]=m[2]
    def number(value):return int(value.split()[0],0)
    def size(d,seen=None):
        if 'byte_size' in d:return number(d['byte_size'])
        if d['tag']=='DW_TAG_pointer_type':return 8
        ref=re.search(r'<0x([0-9a-f]+)>',d.get('type',''))
        if not ref:return 0
        key=int(ref[1],16);seen=set() if seen is None else set(seen)
        if key in seen:return 0
        seen.add(key);n=size(dies[key],seen)
        if d['tag']=='DW_TAG_array_type':
            for c in d['children']:
                if c['tag']=='DW_TAG_subrange_type':
                    n*=number(c['count']) if 'count' in c else number(c.get('upper_bound','-1'))+1
        return n
    result={}
    for d in dies.values():
        if d['tag']=='DW_TAG_variable' and 'external' in d and 'location' in d and 'name' in d:
            name=d['name'].rsplit(': ',1)[-1]
            n=size(d)
            if n:result[name]=n
    return result
