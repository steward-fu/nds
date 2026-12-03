#!/bin/bash
cat detour/disasm.S | grep global | awk '{print "uint32_t pfc_"$2" = 0;"}'
