import pymupdf as pdf
from pathlib import Path
for filename,count,ratio in [('integration-print.pdf',2,612/792),('integration-print-rotated.pdf',1,792/612)]:
    d=pdf.open(Path('build')/filename)
    assert len(d)==count,(filename,len(d))
    for p in d:
        images=p.get_image_info()
        assert images,'Missing print image'
        largest=max(images,key=lambda im:im['width']*im['height'])
        rect=pdf.Rect(largest['bbox'])
        assert abs(rect.width/rect.height-ratio)<.01,(filename,rect,ratio)
        pix=p.get_pixmap(matrix=pdf.Matrix(.5,.5),alpha=False)
        assert all(c>240 for c in pix.pixel(10,10)), 'Print background was inverted'
    print(filename,':',count,'pages; aspect ratio and white background verified')
