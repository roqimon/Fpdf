from pathlib import Path
p=Path('src/main.cpp');s=p.read_text(encoding='utf-8')
a=s.index('    bool ok=first>=0');b=s.index('    DeleteDC(pd.hDC)',a)
s=s[:a]+'    bool ok=PrintPagesToDC(pd.hDC,first,last);\n'+s[b:]
s=s.replace('static void PrintDocument() {','#include "printing.h"\n\nstatic void PrintDocument() {')
p.write_text(s,encoding='utf-8')
