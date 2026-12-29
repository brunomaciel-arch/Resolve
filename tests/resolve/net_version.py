#!/usr/bin/env python3
"""RESOLVE 1.3.5: as regras que viajam pela rede (RS_RULE em rs_cvars.h) têm de ser as de RS_NET_VERSION.

O pacote das regras leva só posição e valor: outra ordem, outra regra ou outro padrão exige outra versão.
Mudou de propósito? Troque RS_NET_VERSION em rs_public.h e rode com --update."""
import hashlib, os, re, sys
root = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
read = lambda *p: open(os.path.join(root, *p), encoding='utf-8').read()
rules = re.findall(r'^RS_CVAR\(\s*(\w+),\s*("[^"]*"|\w+),\s*RS_RULE\b', read('codemp', 'game', 'rs_cvars.h'), re.M)
ver = re.search(r'#define RS_NET_VERSION\s+"([^"]+)"', read('codemp', 'game', 'rs_public.h')).group(1)
now = '%s %d %s' % (ver, len(rules), hashlib.sha256(repr(rules).encode()).hexdigest()[:16])
path = os.path.join(root, 'tests', 'resolve', 'net_version.txt')
if '--update' in sys.argv:
    open(path, 'w').write(now + '\n')
old = open(path).read().strip()
if now != old:
    print('FALHOU: as regras de rede mudaram sem mudar RS_NET_VERSION\n  gravado: %s\n  agora:   %s' % (old, now))
    sys.exit(1)
print('ok: regras de rede da', now)
