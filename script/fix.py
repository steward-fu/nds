#!/usr/bin/python3
import re
import sys
import subprocess

pattern = re.compile(
    r'^\s*([0-9a-fA-F]{8})\s+'
    r'((?:[0-9a-fA-F]{2}\s+){3}[0-9a-fA-F]{2})\s*'
)

with open('detour/disasm.S', 'r') as f:
    lines = f.readlines()

disasm_list = [
    'vst1',
    'vtbl',
    'vld1',
    'vzip',
    'vcvt',
    'vcvt',
    'simdExpand',
    'param',
    'system',
    'poly_out',
    'DAT_0808de8c',
    'DAT_0808de90',
    'translation_cache',
]

replace_list = [
    (
        r'@',
         ':'
    ),
    (
        r'vld1.32\s+\{d26\[\]-d27\[\]\},\s*\[r0\s+:32\]',
         'vld1.32 {d26[]-d27[]}, [r0]'
    ),
]

func = list()

with open('detour/hook.S', 'w') as f:
    for line in lines:
        line = line.rstrip('\r\n')
        if '.global' in line:
            func.append(line.lstrip().split(' ')[1])

        m = pattern.match(line)

        if m:
            addr, opcode = m.groups()
            original_asm = line[m.end():].strip()

            if any(keyword in original_asm for keyword in disasm_list):
                r = subprocess.check_output(
                    ['dis_opcode', opcode],
                    text=True
                )
                asm = r.strip().split(None, 2)[2]
                asm = asm.split(';', 1)[0].strip()
            else:
                asm = original_asm

            if ',' in asm:
                asm = asm.replace(',', ', ')

            line = f'/* {addr} {opcode} */ {asm}'
            line = line.replace('\t', ' ')
            line = re.sub(r' +', ' ', line).strip()
            line = '    ' + line

        for old, new in replace_list:
            line = re.sub(old, new, line)

        f.write(line + '\n')

f = open('detour/pfc.c', 'w')
f.write('// LGPL-2.1 License\r\n')
f.write('// (C) 2026 Steward Fu <steward.fu@gmail.com>\r\n')
f.write('\r\n')
f.write('#define _GNU_SOURCE\r\n')
f.write('#include <stdio.h>\r\n')
f.write('#include <fcntl.h>\r\n')
f.write('#include <unistd.h>\r\n')
f.write('#include <errno.h>\r\n')
f.write('#include <stdlib.h>\r\n')
f.write('#include <stdint.h>\r\n')
f.write('#include <stdarg.h>\r\n')
f.write('#include <stdbool.h>\r\n')
f.write('#include <string.h>\r\n')
f.write('\r\n')
for x in func:
    f.write('uint32_t pfc_{} = 0;\r\n'.format(x))
f.write('\r\n')
f.write('void print_pfc(void)\r\n')
f.write('{\r\n')
f.write('   printf("=== Profile Function Call ===\\r\\n");\r\n')
for x in func:
    f.write('    printf("0x%08x = {}\\r\\n", pfc_{});\r\n'.format(x, x))
f.write('}\r\n')
f.close()

f = open('detour/pfc.h', 'w')
f.write('// LGPL-2.1 License\r\n')
f.write('// (C) 2026 Steward Fu <steward.fu@gmail.com>\r\n')
f.write('\r\n')
f.write('void print_pfc(void);\r\n')
for x in func:
    f.write('void {}(void);\r\n'.format(x))
f.close()

