"""Synthetic local PDF fixtures; no external documents or user data."""
from pathlib import Path
import fitz, hashlib, json
root=Path('tests/fixtures');root.mkdir(exist_ok=True)
doc=fitz.open()
for i in range(24):
    p=doc.new_page(width=612,height=792)
    p.insert_text((42,42),'PANDUAN DESAIN                                      %02d'%(i+1),fontsize=9,color=(.15,.17,.20))
    p.draw_line((42,52),(570,52),color=(.75,.78,.83))
    p.insert_text((42,90),'03 RUANG DAN KOMPOSISI',fontsize=11,color=(.14,.39,.92))
    p.insert_text((42,143),'Ruang untuk ide',fontsize=34,fontname='hebo')
    p.insert_text((42,185),'yang lebih baik',fontsize=34,fontname='hebo')
    p.insert_textbox(fitz.Rect(42,213,560,279),'Ruang yang dirancang dengan baik memberi keleluasaan bagi ide untuk tumbuh, berkolaborasi, dan berkembang menjadi solusi yang lebih bermakna.',fontsize=13,color=(.25,.28,.32))
    p.draw_rect(fitz.Rect(42,300,570,490),fill=(.90,.94,.98),color=None)
    for j in range(6):
        x=62+j*82
        p.draw_rect(fitz.Rect(x,325,x+54,465),fill=(.68-j*.035,.79-j*.025,.91),color=None)
    p.insert_text((62,520),'Sederhana. Jelas. Terarah.',fontsize=22,fontname='hebo')
    p.insert_textbox(fitz.Rect(42,552,570,730),'Dalam desain, ruang bukan sekadar area kosong, melainkan elemen aktif yang membentuk pengalaman. Penggunaan ruang yang tepat membantu informasi lebih mudah dipahami.\n\nRuang untuk membaca, berpikir, dan menemukan gagasan baru. Halaman %d.'%(i+1),fontsize=12,lineheight=1.6)
doc.set_toc([[1,'01 Pendahuluan',1],[1,'02 Prinsip desain',2],[1,'03 Ruang dan komposisi',4],[2,'Ruang untuk ide',4],[2,'Proporsi dan skala',7],[2,'Keseimbangan visual',9],[1,'04 Tipografi',14],[1,'05 Penutup',22]])
doc.save(root/'panduan-desain.pdf')
doc.save(root/'password.pdf',encryption=fitz.PDF_ENCRYPT_AES_256,owner_pw='owner-fixture',user_pw='fpdf-test')
mixed=fitz.open()
for w,h in [(612,792),(842,595),(400,400),(2000,3000)]:
    p=mixed.new_page(width=w,height=h);p.insert_text((30,45),'Ruang ukuran campuran %s x %s'%(w,h),fontsize=14)
mixed.save(root/'mixed.pdf')
scan=fitz.open();p=scan.new_page();pix=doc[0].get_pixmap(matrix=fitz.Matrix(1,1));p.insert_image(p.rect,pixmap=pix);scan.save(root/'scan.pdf')
scan100=fitz.open()
for i in range(100):scan100.insert_pdf(scan)
scan100.save(root/'scan-100.pdf',garbage=4,deflate=True)
nooutline=fitz.open();nooutline.insert_pdf(doc,from_page=0,to_page=0);nooutline.set_toc([]);nooutline.save(root/'no-outline.pdf')
large=fitz.open()
for i in range(100):large.insert_pdf(doc,from_page=i%24,to_page=i%24)
large.save(root/'text-100.pdf',garbage=4,deflate=True)
(root/'corrupt.pdf').write_bytes(b'%PDF-1.7\ncorrupt fixture\n')
(root/'manifest.json').write_text(json.dumps({p.name:{'bytes':p.stat().st_size,'sha256':hashlib.sha256(p.read_bytes()).hexdigest()} for p in root.glob('*.pdf')},indent=2))
print('Created',len(list(root.glob('*.pdf'))),'synthetic PDF fixtures; password: fpdf-test')
