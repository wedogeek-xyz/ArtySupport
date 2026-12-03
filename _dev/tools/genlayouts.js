// Genere les layouts de l'interface (IDs uniques). v0.6.0 : page Outils, icones de type, separation des lignes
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
function image(name,w,h,slotS){return `SizeLayoutWidgetClass "${id('6AFD')}" {
 Name "${name}Size"
${ind(slotS,1)}
 AllowWidthOverride 1
 WidthOverride ${w}
 AllowHeightOverride 1
 HeightOverride ${h}
 {
  ImageWidgetClass "${id('6AFD')}" {
   Name "${name}"
${ind(slot('AlignableSlot',['HorizontalAlign 3','VerticalAlign 3']),3)}
  }
 }
}`;}
function line(name,color,pad='0 6 0 0'){return `SizeLayoutWidgetClass "${id('6AFD')}" {
 Name "${name}"
${ind(slot('LayoutSlot',['HorizontalAlign 3',`Padding ${pad}`]),1)}
 AllowHeightOverride 1
 HeightOverride 2
 {
  ImageWidgetClass "${id('6AFD')}" {
   Name "${name}Image"
${ind(slot('AlignableSlot',['HorizontalAlign 3','VerticalAlign 3']),3)}
   Color ${color}
  }
 }
}`;}
const ORANGE='0.761 0.386 0.08 0.6';
const fill=(w,pad='0 0 0 0')=>slot('LayoutSlot',['HorizontalAlign 3','VerticalAlign 3','SizeMode Fill',`FillWeight ${w}`,`Padding ${pad}`]);
const auto=(pad='0 0 0 0')=>slot('LayoutSlot',['HorizontalAlign 3',`Padding ${pad}`]);
const scroll=(name)=>container('ScrollLayoutWidgetClass',name+'Scroll',fill(1,'0 6 0 0'),[container('VerticalLayoutWidgetClass',name,slot('AlignableSlot',['HorizontalAlign 3','VerticalAlign 0']),[])]);

// --- Contenu principal : 2 pages superposees ---
const listPanel=container('VerticalLayoutWidgetClass','ListPanel',slot('OverlayWidgetSlot',['HorizontalAlign 3','VerticalAlign 3']),[
  text('ListTitle',TXT,auto('4 0 0 8'),'Liste des batteries'),
  line('ListLine',ORANGE,'0 0 0 2'),
  scroll('BatteryRows')]);
const left=container('VerticalLayoutWidgetClass','DetailLeft',fill(1,'0 0 16 0'),[
  container('HorizontalLayoutWidgetClass','InfoRow',auto('4 0 0 8'),[
    image('DetailTypeIcon',96,72,slot('LayoutSlot',['VerticalAlign 0','Padding 0 0 12 0'])),
    text('BatteryInfo',TXT,fill(1),'')]),
  text('FormTitle',TXT,auto('4 8 0 4'),'DEMANDE DE SUPPORT'),
  combo('Ammo','Munition'), edit('Rounds',"Nombre d'obus"), edit('Radius','Dispersion (m)'), edit('Grid','Coordonnees (grille 8/10 chiffres)'),
  edit('CorrN','Correction Nord (m, - = Sud)'), edit('CorrE','Correction Est (m, - = Ouest)'), edit('Burst',"Hauteur ouverture (m)"),
  text('Info',TXTS,auto('4 8 4 0'),'')]);
const right=container('VerticalLayoutWidgetClass','DetailRight',fill(1,'16 0 0 0'),[
  text('MissionsTitle',TXT,auto('4 0 0 4'),'MISSIONS'),
  text('MissionsHeader',TXTS,auto('4 0 0 4'),'ID     Demande                                      Statut'),
  scroll('MissionRows')]);
const toolsLeft=container('VerticalLayoutWidgetClass','ToolsLeft',fill(1,'0 0 16 0'),[
  text('ToolsTitle',TXT,auto('4 0 0 4'),'OUTILS - CALCUL DE POSITION'),
  line('ToolsLine1',ORANGE,'0 0 0 6'),
  text('GpsInfo',TXT,auto('4 0 0 8'),'Position GPS : -'),
  edit('Azimuth','Azimut (milliemes OTAN, 0 a 6400)'), edit('Distance','Distance (m)'),
  button('Calculate','Calculer',slot('LayoutSlot',['HorizontalAlign 0','Padding 4 8 0 8']),200),
  line('ToolsLine2',ORANGE,'0 0 0 6'),
  text('ToolResult',TXT,auto('4 0 0 8'),'Position calculee : -'),
  button('UseResult','Utiliser pour une demande',slot('LayoutSlot',['HorizontalAlign 0','Padding 4 4 0 4']),280,'0.35 0.38 0.32')]);
const toolsRight=container('VerticalLayoutWidgetClass','ToolsRight',fill(1,'16 0 0 0'),[
  text('AngleTitle',TXT,auto('4 0 0 4'),"CONVERSION D'ANGLES"),
  line('AngleLine1',ORANGE,'0 0 0 6'),
  combo('AngleUnit','Unite de depart'), edit('AngleValue','Angle'),
  button('Convert','Convertir',slot('LayoutSlot',['HorizontalAlign 0','Padding 4 8 0 8']),200),
  line('AngleLine2',ORANGE,'0 0 0 6'),
  text('AngleResult',TXT,auto('4 0 0 8'),'Resultat : -'),
  button('UseAngle','Utiliser comme azimut',slot('LayoutSlot',['HorizontalAlign 0','Padding 4 4 0 4']),280,'0.35 0.38 0.32')]);
const toolsPanel=container('HorizontalLayoutWidgetClass','ToolsPanel',slot('OverlayWidgetSlot',['HorizontalAlign 3','VerticalAlign 3']),[toolsLeft,toolsRight],['"Is Visible" 0']);
const detailPanel=container('HorizontalLayoutWidgetClass','DetailPanel',slot('OverlayWidgetSlot',['HorizontalAlign 3','VerticalAlign 3']),[left,right],['"Is Visible" 0']);
// v0.7.1 : bandeau du haut (position GPS, etat des donnees, couverture satellite) au-dessus des pages
const statusBar=container('HorizontalLayoutWidgetClass','StatusBar',auto('0 0 0 4'),[
  text('StatusPos',TXT,fill(3,'4 0 8 0'),'POS : -'),
  text('SendStatus',TXTS,fill(4,'0 4 8 0'),''),
  text('DataStatus',TXTS,fill(4,'0 4 8 0'),''),
  image('SatIcon',32,32,slot('LayoutSlot',['VerticalAlign 1','Padding 0 0 6 0'])),
  text('SatPercent',TXT,slot('LayoutSlot',['VerticalAlign 1','Padding 0 0 4 0']),'-')]);
const pages=container('OverlayWidgetClass','Pages',fill(1),[listPanel,detailPanel,toolsPanel]);
const rootV=container('VerticalLayoutWidgetClass','RootLayout',slot('AlignableSlot',['HorizontalAlign 3','VerticalAlign 3']),[statusBar,line('StatusLine',ORANGE,'0 0 0 8'),pages]);
const content=`SizeLayoutWidgetClass {\n Name "ARTY_ContentRoot"\n${ind(slot('OverlayWidgetSlot',['HorizontalAlign 3','VerticalAlign 3']),1)}\n AllowWidthOverride 1\n WidthOverride 1140\n AllowHeightOverride 1\n HeightOverride 720\n {\n${ind(rootV,2)}\n }\n}\n`;

// --- Ligne batterie ---
n=0x100;
const bRowContent=container('HorizontalLayoutWidgetClass','RowContent',auto('0 6 0 6'),[
  image('TypeIcon',80,60,slot('LayoutSlot',['VerticalAlign 1','Padding 4 0 12 0'])),
  text('Ident',TXTS,fill(3,'4 0 8 0'),''),
  text('Stocks',TXTS,fill(3,'0 0 8 0'),''),
  text('State',TXTS,fill(3,'0 0 8 0'),''),
  button('View','Voir',slot('LayoutSlot',['VerticalAlign 1','Padding 0 0 4 0']),100)]);
const bRow=`VerticalLayoutWidgetClass {\n Name "ARTY_BatteryRow"\n${ind(slot('LayoutSlot',['HorizontalAlign 3','Padding 0 0 0 0']),1)}\n {\n${[bRowContent, line('RowSeparator',ORANGE,'0 0 0 0')].map(c=>ind(c,2)).join('\n')}\n }\n}\n`;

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
