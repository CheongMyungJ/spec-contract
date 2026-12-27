import base,json
it=base.items(base.chapters()); k=json.load(open('items/map.json'))
json.dump([{'id':i,'title':it[i][1].split('\n')[0].split(' ',2)[2]} for i in it if k[i][0]=='P'],open('product/own.json','w'),ensure_ascii=False,indent=0)
