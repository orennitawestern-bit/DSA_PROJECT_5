from pathlib import Path
import tempfile, subprocess, sys
exe = str(Path(sys.argv[1]).resolve()) if len(sys.argv) > 1 else str(Path("build/PRO_CTDL_5").resolve())
with tempfile.TemporaryDirectory() as td:
 p=Path(td); (p/'Ve').mkdir(); (p/'Admin.txt').write_text('admin|pw\n'); (p/'MayBay.txt').write_text('MB1|5\n'); (p/'ChuyenBay.txt').write_text('DONE|MB1|2099-12-31|Hue|3|DONE_1|2,3,4,5\nOPEN|MB1|2099-12-31|Hue|1|OPEN_1|2,3,4,5\nWAIT|MB1|2099-12-31|Hue|1||1,2,3,4,5\nFREE|MB1|2099-12-31|Hue|1||1,2,3,4,5\n'); (p/'Ve'/'DONE_1.txt').write_text('DONE_1|DONE|111111111|Test A|1\n'); (p/'Ve'/'OPEN_1.txt').write_text('OPEN_1|OPEN|222222222|Test B|1\n'); (p/'KhachHang.txt').write_text('1|333333333|Test C|WAIT|1\n');
 def run(seq):
  result=subprocess.run([exe,td],input='\n'.join(seq)+'\n',text=True,capture_output=True,timeout=5)
  assert result.returncode==0, result.stderr
  return result.stdout
 def count(s,k,n): assert s.count(k)==n,(k,s.count(k),n)
 # Three failed fields terminate the entire program; no fourth attempt or menu.
 for seq in [ ['','3','bad','bad','bad','admin','pw'],
              ['','3','admin','no','no','no','pw'],
              ['','3','bad','admin','no','no','pw'],
              ['','3','bad','ESC','3','admin','no','no','pw'] ]:
  s=run(seq)
  assert 'Dang nhap sai 3 lan. Chuong trinh se thoat.' in s
  assert 'Dang nhap thanh cong.' not in s
  for n in [2,1,0]: assert f'Con {n} lan thu.' in s
 s=run(['','3','admin','pw','8','','3','1','OPEN','','0','','0','4','OPEN','','0'])
 assert 'Ho va ten' in s and 'CMND/CCCD' in s and '0001' in s
 for line in s.splitlines():
  if 'Ho va ten' in line and 'CMND/CCCD' in line:
   assert line.index('Ho va ten') < line.index('CMND/CCCD')
 assert '[0002]' in s and '<0001>' in s
 # Successful login resets the failure counter for the next login.
 s=run(['','3','bad','admin','no','pw','0','3','bad','admin','no','no'])
 assert s.count('Dang nhap thanh cong.') == 1
 assert s.count('Con 2 lan thu.') == 2 and s.count('Con 1 lan thu.') == 2
 assert s.count('Dang nhap sai 3 lan. Chuong trinh se thoat.') == 1
 # Four-digit display at all boundaries, using a temporary flight with 1000 seats.
 planes = (p/'MayBay.txt').read_text(); flights = (p/'ChuyenBay.txt').read_text()
 (p/'MayBay.txt').write_text(planes + 'BIG|1000\n')
 (p/'ChuyenBay.txt').write_text(flights + 'BIGFL|BIG|2099-12-31|Hue|1||\n')
 s=run(['','4','BIGFL','','0'])
 for seat in ['0001','0009','0010','0099','0100','0999','1000']:
  assert '[' + seat + ']' in s, seat
 (p/'MayBay.txt').write_text(planes); (p/'ChuyenBay.txt').write_text(flights)
 s=run(['','9','2','BAD','DONE','OPEN','1','2.5','0x2','2','abc','222222222','444444444','Name 1','nguyen van a','','0'])
 count(s,'Ma chuyen bay: ',3); count(s,'Chon ghe trong (0 de quay lai): ',4); count(s,'CMND/CCCD (9 hoac 12 chu so): ',3); count(s,'Ho ten: ',2); assert '[THANH CONG] Da them vao hang doi' in s
 assert '444444444|Nguyen Van A|OPEN|2' in (p/'KhachHang.txt').read_text()
 s=run(['','3','bad','admin','no','pw','4','MB1','MB2','abc','0','6','','5','OPEN','NEW','??','MISSING','MB2','6-10-2009','06-10-2009','30-02-2099','31-12-2099','','A|B','Hue','','2','missing','DONE_1','OPEN_1','','6','DONE','WAIT','FREE','1','3','','0','0'])
 count(s,'Username : ',2); count(s,'Password : ',2); count(s,'So hieu may bay moi: ',2); count(s,'So cho (1..1000): ',3); count(s,'Ma chuyen bay moi: ',2); count(s,'So hieu may bay: ',3); count(s,'Ngay khoi hanh (DD-MM-YYYY): ',4); count(s,'San bay den: ',3); count(s,'Ma ve can tra: ',3); count(s,'Ma chuyen bay: ',3); count(s,'0 = Huy, 3 = Hoan tat: ',2); assert '[THANH CONG] Da cap nhat trang thai.' in s
 assert 'NEW|MB2|31-12-2099|Hue|1|' in (p/'ChuyenBay.txt').read_text(); assert 'FREE|MB1|31-12-2099|Hue|3|' in (p/'ChuyenBay.txt').read_text(); assert not (p/'Ve'/'OPEN_1.txt').exists()
 s=run(['','3','admin','pw','5','ABORT','ESC','1','bad','','1','','2','','0','0','0']); assert 'ABORT|' not in (p/'ChuyenBay.txt').read_text(); assert 'Lua chon khong hop le.' in s; assert 'Da cap ve: WAIT_1' in s and 'Da huy yeu cau cho dau hang.' in s and 'Da cap ve: OPEN_2' not in s
 # Enter at the choice prompt is invalid, and never issues an extra ticket.
 count(s,'Da cap ve: WAIT_1',1); count(s,'Enter: Tiep tuc | ESC: Thoat: ',2)
 assert (p/'KhachHang.txt').read_text().strip() == ''
 assert 'Hang doi da rong.' in s
 assert not (p/'Ve'/'OPEN_2.txt').exists()
 assert '31-12-2099' in (p/'ChuyenBay.txt').read_text()
 s=run(['','4','NEW','','0'])
 assert '31-12-2099' in s
 # Redirected console fallback width is 79; the entire seat grid is 50 columns.
 rows=s.splitlines(); idx=next(i for i,line in enumerate(rows) if 'DAU MAY BAY' in line)
 grid=rows[idx+1:idx+4]
 assert all(len(line)-len(line.lstrip())==14 and len(line.strip())==50 for line in grid),grid
 s=run(['','3','admin','pw','1','1','ESC','0','0'])
 assert 'Hang doi rong, khong co yeu cau de xu ly.' in s
 print('UI integration tests passed: menu, booking, login, add plane/flight, refund, status, ESC, queue.')
