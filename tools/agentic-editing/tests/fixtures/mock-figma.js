// Small Plugin API model for bridge transaction tests, not a rendering emulator.
let nextId=0;const allNodes=new Map();
const page={id:'page',children:[],appendChild(node){if(node.parent)node.parent.children.splice(node.parent.children.indexOf(node),1);this.children.push(node);node.parent=this;}};
function make(type) {
  const data={};const node={id:String(++nextId),type,name:type,x:0,y:0,width:1,height:1,visible:true,parent:null,
    get relativeTransform(){return [[1,0,this.x],[0,1,this.y]];},
    resize(w,h){this.width=w;this.height=h;},
    getSharedPluginData(ns,key){return data[ns+':'+key]||'';},
    setSharedPluginData(ns,key,value){data[ns+':'+key]=value;},
    remove(){for(const c of [...(this.children||[])])c.remove();if(this.parent){this.parent.children.splice(this.parent.children.indexOf(this),1);this.parent=null;}allNodes.delete(this.id);}
  };
  if(type==='FRAME'){node.children=[];node.appendChild=page.appendChild;}
  if(type==='VECTOR')node.vectorPaths=[];
  if(type==='TEXT')node.characters='';
  allNodes.set(node.id,node);page.appendChild(node);return node;
}
const figma={editorType:'figma',currentPage:page,loadFontAsync:async()=>{},
  getNodeByIdAsync:async id=>allNodes.get(id)||null,
  createFrame:()=>make('FRAME'),createVector:()=>make('VECTOR'),
  createEllipse:()=>make('ELLIPSE'),createText:()=>make('TEXT'),
  viewport:{scrollAndZoomIntoView(){}}};
