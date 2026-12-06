import os,sys,time,signal,subprocess,json
from pathlib import Path
ROOT=Path('/ros2_ws')
LOG=ROOT/'results'/'verification'
LOG.mkdir(parents=True,exist_ok=True)
ENV=os.environ.copy(); ENV['RCUTILS_COLORIZED_OUTPUT']='0'; ENV['PYTHONUNBUFFERED']='1'
results=[]

def run(args,name,timeout=30,expect=0):
 p=subprocess.run(args,cwd=ROOT/'results',env=ENV,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,timeout=timeout)
 (LOG/(name+'.log')).write_text(p.stdout)
 if expect is not None: assert p.returncode==expect,(name,p.returncode,p.stdout[-4000:])
 return p.stdout

def start(args,name):
 f=(LOG/(name+'.log')).open('w')
 p=subprocess.Popen(args,cwd=ROOT,env=ENV,stdout=f,stderr=subprocess.STDOUT,start_new_session=True)
 p.log_file=f; p.log_path=LOG/(name+'.log')
 return p

def stop(p):
 if p.poll() is None:
  os.killpg(p.pid,signal.SIGINT)
  try:p.wait(timeout=8)
  except subprocess.TimeoutExpired:os.killpg(p.pid,signal.SIGKILL);p.wait()
 p.log_file.close()

def wait_for(p,text,timeout=35):
 end=time.monotonic()+timeout
 while time.monotonic()<end:
  content=p.log_path.read_text(errors='replace')
  if text in content:return content
  if p.poll() is not None:raise AssertionError((str(p.log_path),'early exit',content[-5000:]))
  time.sleep(.15)
 raise AssertionError((str(p.log_path),'timeout',content[-5000:]))

def hotel(kind,season,fail=False,extra=None):
 name=f'{kind}_{season}'+('_failure' if fail else '')
 server=start(['ros2','run','lab3_hotel','room_service_executor','--ros-args','-p','step_duration:=0.01','-p',f'cleaning_failures:={5 if fail else 2}']+(extra or []),name+'_server')
 try:
  wait_for(server,'/execute_task')
  if kind=='bt':
   text=run(['ros2','run','lab3_hotel','bt_orchestrator','--ros-args','-p',f'season:={season}','-p','tick_period_ms:=10'],name,45,1 if fail else 0)
   assert ('FAILURE' if fail else 'SUCCESS') in text
  else:
   fsm=start(['ros2','run','lab3_hotel_fsm','sm_hotel_cleaning_node','--ros-args','-p',f'season:={season}'],name)
   try:text=wait_for(fsm,'>>> StMissionFailed' if fail else '>>> StMissionComplete',60)
   finally:stop(fsm)
  if not fail:
   blanket={'winter':'warm_duvet','summer':'light_blanket','spring':'all_season_duvet','autumn':'all_season_duvet'}[season]
   server_text=server.log_path.read_text(errors='replace')
   assert blanket in server_text,(name,server_text[-2000:])
  results.append(name);print('PASS',name,flush=True)
 finally:stop(server)
 time.sleep(.4)

for kind in ['bt','fsm']:
 for season in ['winter','summer','spring','autumn']:hotel(kind,season)
 hotel(kind,'winter',True)

for name,params in [('no_delay',[]),('delay',['actuation_delay:=0.1','feedback_delay:=0.05']),('compensated',['actuation_delay:=0.1','feedback_delay:=0.05','compensate:=true'])]:
 args=['ros2','run','lab3_control','delay_sim','--ros-args','-p',f'output_csv:={name}.csv']
 for par in params:args+=['-p',par]
 print(run(args,name+'_metrics'),flush=True)
 results.append(name)
run(['ros2','run','lab3_control','delay_sim','--ros-args','-p','sweep:=true','-p','output_csv:=sweep.csv'],'sweep',45)
import csv
with (ROOT/'results/sweep.csv').open() as f:assert len(list(csv.DictReader(f)))==30
run(['ros2','run','lab3_control','plot_results.py','fig_compensation.png','no_delay.csv:Без затримок','delay.csv:Затримка 150 мс','compensated.csv:З предиктором'],'plot')
results.append('sweep_30_and_plot')

control=start(['ros2','launch','lab3_control','control.launch.py'],'control_launch')
try:
 wait_for(control,'p_controller_compensated',45)
 end=time.monotonic()+45
 while True:
  text=run(['ros2','control','list_controllers'],'controllers_initial',15,None)
  if 'p_controller_compensated' in text and 'inactive' in text and text.count('active')>=3:break
  assert time.monotonic()<end,text
  time.sleep(.5)
 interfaces=run(['ros2','control','list_hardware_interfaces'],'hardware_interfaces')
 assert 'joint1/velocity' in interfaces and 'claimed' in interfaces
 state=run(['ros2','topic','echo','/p_controller/state','std_msgs/msg/Float64MultiArray','--once'],'controller_state',20)
 assert 'data:' in state
 conflict=run(['ros2','control','set_controller_state','p_controller_compensated','active'],'conflict',20,None)
 assert 'Error' in conflict or 'Failed' in conflict or 'failed' in conflict,conflict
 run(['ros2','control','set_controller_state','p_controller','inactive'],'deactivate_p')
 run(['ros2','control','set_controller_state','p_controller_compensated','active'],'activate_comp')
 switched=run(['ros2','control','list_controllers'],'controllers_switched')
 assert 'p_controller_compensated' in switched
 run(['ros2','topic','pub','--once','/p_controller_compensated/target','std_msgs/msg/Float64','{data: 0.1}'],'new_target',20)
 wait_for(control,'0.1000',20)
 state2=run(['ros2','topic','echo','/p_controller_compensated/state','std_msgs/msg/Float64MultiArray','--once'],'comp_state',20)
 assert 'data:' in state2
 run(['ros2','control','switch_controllers','--deactivate','p_controller_compensated','--activate','p_controller'],'switch_back',20)
 results.append('ros2_control_conflict_switch_target')
 print('PASS ros2_control',flush=True)
finally:stop(control)
(LOG/'summary.json').write_text(json.dumps({'passed':results},ensure_ascii=False,indent=2))
print('ALL PASS',len(results),flush=True)
