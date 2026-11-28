const fileInput=document.getElementById('project');
const button=document.getElementById('convert');
const report=document.getElementById('report');
const SUPPORTED=new Set([
'event_whenflagclicked','event_whenkeypressed','motion_movesteps','motion_turnright',
'motion_turnleft','motion_gotoxy','motion_changexby','motion_changeyby',
'motion_setx','motion_sety','looks_show','looks_hide','looks_say',
'control_repeat','control_forever','control_wait','data_setvariableto',
'data_changevariableby','operator_add','operator_subtract','operator_multiply',
'operator_divide','operator_equals','operator_lt','operator_gt','operator_and',
'operator_or','operator_not'
]);
function cleanBlock(block){
  return {opcode:block.opcode,fields:block.fields||{},inputs:block.inputs||{},next:block.next||null,
    topLevel:!!block.topLevel,shadow:!!block.shadow};
}
function download(data,name){
  const blob=new Blob([JSON.stringify(data)],{type:'application/json'});
  const url=URL.createObjectURL(blob);const a=document.createElement('a');
  a.href=url;a.download=name;a.click();URL.revokeObjectURL(url);
}
button.addEventListener('click',async()=>{
  const file=fileInput.files&&fileInput.files[0];
  if(!file){report.textContent='Select a Scratch .sb3 file first.';return;}
  if(!window.JSZip){report.textContent='Could not load the ZIP reader. Check your internet connection and reload.';return;}
  button.disabled=true;report.textContent='Reading Scratch project…';
  try{
    const zip=await JSZip.loadAsync(file);
    const projectFile=zip.file('project.json');
    if(!projectFile)throw new Error('This .sb3 archive does not contain project.json.');
    const project=JSON.parse(await projectFile.async('string'));
    if(!project.targets||!Array.isArray(project.targets))throw new Error('Invalid Scratch project: no targets list.');
    const unsupported=new Set(),targets=[];
    for(const target of project.targets){
      const blocks=Object.values(target.blocks||{}).filter(b=>b&&b.opcode);
      for(const b of blocks)if(!SUPPORTED.has(b.opcode))unsupported.add(b.opcode);
      const costumes=[];
      for(const c of target.costumes||[]){
        const asset=zip.file(c.md5ext);
        costumes.push({name:c.name,md5ext:c.md5ext||null,data:asset?await asset.async('base64'):null,
          bitmapResolution:c.bitmapResolution||1,rotationCenterX:c.rotationCenterX||0,rotationCenterY:c.rotationCenterY||0});
      }
      targets.push({name:target.name,isStage:!!target.isStage,x:target.x||0,y:target.y||0,
        direction:target.direction||90,size:target.size||100,visible:target.visible!==false,
        costumes,variables:target.variables||{},lists:target.lists||{},
        blocks:Object.fromEntries(blocks.map(b=>[b.id,cleanBlock(b)]))});
    }
    const output={format:'mbgame',formatVersion:1,source:'scratch3',project:{name:project.projectName||file.name.replace(/\.sb3$/i,''),meta:project.meta||{}},targets,
      conversion:{supportedOpcodes:[...SUPPORTED],unsupportedOpcodes:[...unsupported],notes:[
        'Scratch blocks are preserved as a structured graph; this is not the full Scratch VM.',
        'Costume assets are embedded as base64 data.',
        'Unsupported blocks need a compatible runtime implementation before they can execute.'
      ]}};
    const outName=file.name.replace(/\.sb3$/i,'')+'.mbgame';
    download(output,outName);
    report.textContent='Conversion complete.\nSprites/stage: '+targets.length+
      '\nBlocks: '+targets.reduce((n,t)=>n+Object.keys(t.blocks).length,0)+
      '\nUnsupported block types: '+unsupported.size+
      (unsupported.size?'\n'+[...unsupported].sort().join('\n'):'\nNone found in this project.')+
      '\n\nSaved: '+outName;
  }catch(e){report.textContent='Conversion failed: '+e.message;}
  finally{button.disabled=false;}
});
