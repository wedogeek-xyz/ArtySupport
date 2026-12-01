// Genere les layouts de l'interface v0.2.0 (IDs uniques)
const fs=require('fs'),path=require('path');
const out=process.argv[2];
let n=0; const id=(p)=>'{'+p+(++n).toString(16).toUpperCase().padStart(16-p.length,'0')+'}';
const TXT='{3132F64DB8B4CB44}UI/layouts/WidgetLibrary/TextWidgets/Text_Body.layout';
const TXTS='{B537936D5B7E2BA1}UI/layouts/WidgetLibrary/TextWidgets/Text_BodySmall.layout';
const BTN='{75C912A1C89BE6C2}UI/layouts/WidgetLibrary/Buttons/WLib_ButtonText.layout';
const COMBO='{4B5AE6E64037FFB4}UI/layouts/WidgetLibrary/ComboBox/WLib_ComboBox.layout';
const EDIT='{0022F0B45ADBC5AC}UI/layouts/WidgetLibrary/EditBox/WLib_EditBox.layout';
const ind=(s,k)=>s.split('\n').map(l=>l?' '.repeat(k)+l:l).join('\n');
function slot(kind,props){return `Slot ${kind} "${id('6AFD')}" {\n${props.map(p=>' '+p).join('\n')}\n}`;}
function text(name,prefab,slotS,t,extra=[]){return `TextWidgetClass "${id('6AFD')}" : "${prefab}" {\n Name "${name}"\n${ind(slotS,1)}\n Text "${t}"\n${extra.map(e=>' '+e).join('\n')}${extra.length?'\n':''}}`;}
function button(name,label,slotS,w=110,col='0.761 0.386 0.08'){return `ButtonWidgetClass "${id('6AFD')}" : "${BTN}" {
 Name "${name}"
${ind(slotS,1)}
 components {
  SCR_ButtonTextComponent "{5548F0143AE99095}" {
   m_BackgroundDefault ${col} 0.55
   m_BackgroundHovered ${col} 0.9
   m_BackgroundClicked ${col} 1
   m_sText "${label}"
  }
 }
 {
  SizeLayoutWidgetClass "{5548EB41A8E48247}" {
   Prefab "{5548EB41A8E48247}"
   AllowWidthOverride 1
   WidthOverride ${w}
   AllowHeightOverride 1
   HeightOverride 34
   {
    OverlayWidgetClass "{5548EB41A8E48245}" {
     Prefab "{5548EB41A8E48245}"
     {
      TextWidgetClass "{5548F014E72FB9DA}" {
       Prefab "{5548F014E72FB9DA}"
       Slot OverlayWidgetSlot "{55708DE55528756B}" {
        HorizontalAlign 1
        VerticalAlign 1
       }
      }
     }
    }
   }
  }
 }
}`;}
function combo(name,label){return `ButtonWidgetClass "${id('6AFD')}" : "${COMBO}" {\n Name "${name}"\n${ind(slot('LayoutSlot',['HorizontalAlign 3','Padding 0 2 0 2']),1)}\n components {\n  SCR_ComboBoxComponent "{546B1D464BC32853}" {\n   m_sLabel "${label}"\n  }\n }\n}`;}
function edit(name,label){return `ButtonWidgetClass "${id('6AFD')}" : "${EDIT}" {\n Name "${name}"\n${ind(slot('LayoutSlot',['HorizontalAlign 3','Padding 0 2 0 2']),1)}\n components {\n  SCR_EditBoxComponent "{547290FFBD5B33E9}" {\n   m_sLabel "${label}"\n   m_bShowWriteIcon 0\n  }\n }\n}`;}
function container(cls,name,slotS,children,extra=[]){return `${cls} "${id('6AFD')}" {\n Name "${name}"\n${ind(slotS,1)}\n${extra.map(e=>' '+e).join('\n')}${extra.length?'\n':''} {\n${children.map(c=>ind(c,2)).join('\n')}\n }\n}`;}
const fill=(w,pad='0 0 0 0')=>slot('LayoutSlot',['HorizontalAlign 3','VerticalAlign 3','SizeMode Fill',`FillWeight ${w}`,`Padding ${pad}`]);
const auto=(pad='0 0 0 0')=>slot('LayoutSlot',['HorizontalAlign 3',`Padding ${pad}`]);
const scroll=(name)=>container('ScrollLayoutWidgetClass',name+'Scroll',fill(1,'0 6 0 0'),[container('VerticalLayoutWidgetClass',name,slot('AlignableSlot',['HorizontalAlign 3','VerticalAlign 0']),[])]);

// --- Contenu principal : 2 pages superposees ---
const listPanel=container('VerticalLayoutWidgetClass','ListPanel',slot('OverlayWidgetSlot',['HorizontalAlign 3','VerticalAlign 3']),[
  text('ListTitle',TXT,auto('4 0 0 8'),'Liste des batteries'),
  scroll('BatteryRows')]);
const left=container('VerticalLayoutWidgetClass','DetailLeft',fill(1,'0 0 16 0'),[
  text('BatteryInfo',TXT,auto('4 0 0 8'),''),
  text('FormTitle',TXT,auto('4 8 0 4'),'DEMANDE DE SUPPORT'),
  combo('Ammo','Munition'), edit('Rounds',"Nombre d'obus"), edit('Radius','Dispersion (m)'), edit('Grid','Coordonnees (grille 8/10 chiffres)'),
  edit('CorrN','Correction Nord (m, - = Sud)'), edit('CorrE','Correction Est (m, - = Ouest)'), edit('Burst',"Hauteur ouverture (m)"),
  text('Info',TXTS,auto('4 8 4 0'),'')]);
const right=container('VerticalLayoutWidgetClass','DetailRight',fill(1,'16 0 0 0'),[
  text('MissionsTitle',TXT,auto('4 0 0 4'),'MISSIONS'),
  text('MissionsHeader',TXTS,auto('4 0 0 4'),'ID     Demande                                      Statut'),
  scroll('MissionRows')]);
const detailPanel=container('HorizontalLayoutWidgetClass','DetailPanel',slot('OverlayWidgetSlot',['HorizontalAlign 3','VerticalAlign 3']),[left,right],['"Is Visible" 0']);
const content=`SizeLayoutWidgetClass {\n Name "ARTY_ContentRoot"\n${ind(slot('OverlayWidgetSlot',['HorizontalAlign 3','VerticalAlign 3']),1)}\n AllowWidthOverride 1\n WidthOverride 1140\n AllowHeightOverride 1\n HeightOverride 720\n {\n${ind(container('OverlayWidgetClass','Pages',slot('AlignableSlot',['HorizontalAlign 3','VerticalAlign 3']),[listPanel,detailPanel]),2)}\n }\n}\n`;

// --- Ligne batterie ---
n=0x100;
const bRow=`HorizontalLayoutWidgetClass {\n Name "ARTY_BatteryRow"\n${ind(slot('LayoutSlot',['HorizontalAlign 3','Padding 0 4 0 4']),1)}\n {\n${[
  text('Ident',TXTS,fill(3,'4 0 8 0'),''),
  text('Stocks',TXTS,fill(3,'0 0 8 0'),''),
  text('State',TXTS,fill(3,'0 0 8 0'),''),
  button('View','Voir',slot('LayoutSlot',['VerticalAlign 1','Padding 0 0 4 0']),100)].map(c=>ind(c,2)).join('\n')}\n }\n}\n`;

// --- Ligne mission ---
n=0x200;
const mRow=`HorizontalLayoutWidgetClass {\n Name "ARTY_MissionRow"\n${ind(slot('LayoutSlot',['HorizontalAlign 3','Padding 0 2 0 2']),1)}\n {\n${[
  text('Id',TXTS,fill(1,'4 0 4 0'),''),
  text('Desc',TXTS,fill(6,'0 0 4 0'),''),
  text('Status',TXTS,fill(3,'0 0 4 0'),''),
  button('Stop','Stop',slot('LayoutSlot',['VerticalAlign 1','Padding 0 0 4 0']),80,'0.75 0.2 0.15'),
  button('Resume','Reprendre',slot('LayoutSlot',['VerticalAlign 1','Padding 0 0 4 0']),120,'0.35 0.38 0.32')].map(c=>ind(c,2)).join('\n')}\n }\n}\n`;

fs.writeFileSync(path.join(out,'ARTY_FireMissionContent.layout'),content);
fs.writeFileSync(path.join(out,'ARTY_BatteryRow.layout'),bRow);
fs.writeFileSync(path.join(out,'ARTY_MissionRow.layout'),mRow);
console.log('ok');
