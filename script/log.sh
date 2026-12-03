#!/bin/bash
cat detour/disasm.S | grep global | awk '{print "printf(\x22%08d = "$2"\\n\x22, pfc_"$2");"}'
