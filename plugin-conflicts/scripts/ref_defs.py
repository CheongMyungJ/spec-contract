X['A-3']=dict(dict={'defs':{'TempRealMax':{'expr':"max(LOG.Smart_SensorTemp if (Temp.SensorPresent and Temp.HasLast and Temp.FailCount == 0) else 0, Temp.OthersMax)",'desc':'그때 실제로 잰 값 가운데 가장 높은 것'}}},
 req=[R(1,'not San.Paused','SanWorkLeft and pre(TempAnyNormal) and pre(TempRealMax) > 0 and pre(TempRealMax) <= 333')])
X['D-3']=dict(req=[R(1,"Done and (AE.WatchRetained or AE.Raised == 'TelemetryChanged')","cmd.op == 'SetFeatures' and cmd.FID == 'AsyncEventCfg' and SF.AE_TelemetryChanged and not cmd.SV and cmd.NsidKind == 'Zero' and pre(LOG.TelCtrl_Avail) and AE.Watch == 'TelemetryChanged' and not pre(FEAT.AsyncEventCfg_TelemetryChanged)")])
X['C-5old']=dict(dict={'signals':{'Fault.Before':{'t':'bool','owner':'env','desc':'출하 뒤 이 단계보다 먼저 공유 부품이 고장 났거나 부팅이 되풀이해 실패한 적이 있음'}}},
 req=[R(1,"LOG.TelCtrl_Captures and LOG.TelCtrl_ReasonCode == 5","rise(LOG.Smart_BackupFailed) and not Fault.Before and TelCause == 5 and not AnyReset and not TelReadNow and not pre(Tel.Held)")])
X['Co1']=dict(req=[R(1,"Blk.DataNew == pre(Blk.DataNew)","pre(NS.WPS) != 'None' and NS.WPS != 'None' and Oio.OnNs")])
X['Co2']=dict(req=[R(1,"cqe.status != 'NsNotReady'","WpMoves and not WpRefused and cmd.WPS == 'None' and pre(CSTS.RDY)")],props=["not (Loc.State == 'Failed' and NS.WPS != 'None')"])
X['C-2']=dict(dict={'signals':{'Host.QuietSmall':{'t':'bool','owner':'env','desc':'이 컨트롤러를 쓰는 서버가 낸 I/O가 모두 작고, 새 I/O를 더 내지 않으며, 완료 큐 항목을 제때 꺼냄'}}},
 req=[R(1,"cqe.status != 'SequenceError'","NonOpCmd and Host.QuietSmall")])
X['C-1']=dict(req=[R(1,"IE.Stage == pre(IE.Stage)","SetsWps and IeHit")])
X['Ds1']=dict(dict={'signals':{
  'Inv.Made':{'t':'bool','owner':'env','desc':'이 단계에 살펴보는 네임스페이스가 생성되어 생성 이벤트가 로그에 기록됨'},
  'Inv.AllDone':{'t':'bool','owner':'env','desc':'이 단계에 전체 삭제가 완료되어 전체 삭제 이벤트 하나가 로그에 기록됨'},
  'Inv.Real':{'t':'bool','owner':'ctrl','cover':'total','init':False,'desc':'살펴보는 네임스페이스가 드라이브에 실제로 있음'},
  'Inv.Replay':{'t':'bool','owner':'ctrl','cover':'total','init':False,'desc':'받아 둔 목록에 이벤트를 남은 순서대로 적용한 결과에 살펴보는 네임스페이스가 있음'}}},
 req=[R(1,"Inv.Real == (Inv.Made or (pre(Inv.Real) and not (Inv.AllDone and pre(NsDel.Committed))))"),R(2,"Inv.Replay == (Inv.Made or (pre(Inv.Replay) and not Inv.AllDone))")],props=["Inv.Replay == Inv.Real"])
X['C-5']=dict(dict={'signals':{'Fault.Before':{'t':'bool','owner':'env','desc':'출하 뒤 이 단계보다 먼저 공유 부품이 고장 났거나 부팅이 되풀이해 실패한 적이 있음'},'Fault.Backup':{'t':'bool','owner':'env','desc':'이 단계에 전원 차단 보호 회로가 고장 남'}}},
 req=[R(1,"LOG.TelCtrl_Captures and LOG.TelCtrl_ReasonCode == 5","Fault.Backup and not Fault.Before and not pre(LOG.Smart_BackupFailed) and TelCause == 5 and not AnyReset and not TelReadNow and not pre(Tel.Held)"),R(2,"LOG.Smart_BackupFailed","Fault.Backup")])
