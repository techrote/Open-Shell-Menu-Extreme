// UXUI-Extreme: authoring contracts, not a claim of native rendering acceptance.
import test from "node:test";
import assert from "node:assert/strict";
import {readFileSync} from "node:fs";
import {DPIS, COLOR_KEYS, buildFiles, validateCatalog, rgb, colorref, contrast, bmp} from "../tools/extreme_skins_core.mjs";
const catalog = JSON.parse(readFileSync(new URL("../Src/Skins/Extreme/catalog.json", import.meta.url), "utf8"));
const files = buildFiles(catalog);

function dimensions(data) {
  const v = new DataView(data.buffer, data.byteOffset, data.byteLength);
  assert.equal(v.getUint32(14, true), 40);
  return {width:v.getInt32(18,true), height:v.getInt32(22,true), bpp:v.getUint16(28,true)};
}
function pixelAt(data, x, y) {
  const {width,height,bpp}=dimensions(data), stride=bpp/8, pitch=(width*stride+3)&~3;
  const offset=54+(height-1-y)*pitch+x*stride;
  return [data[offset+2],data[offset+1],data[offset],...(bpp===32?[data[offset+3]]:[])];
}
function resources(family) {
  return new Map([...files[family.directory + "/Extreme" + family.directory + ".rc"].matchAll(/^(\d+) BITMAP "([^"]+)"/gm)].map(m => [
    m[1], files[family.directory + "/" + m[2].replaceAll("\\\\","/")]
  ]));
}
function evaluate(expression, values) {
  const tokens = expression.trim().split(/\s+/);
  let result = true, negate = false;
  for (const token of tokens) {
    if (token === "AND") continue;
    if (token === "NOT") { negate = !negate; continue; }
    const on = token === "TRUE" || values.has(token);
    result = result && (negate ? !on : on); negate = false;
  }
  return result;
}
// A restricted interpreter for this generated grammar catches missing resources,
// broken conditional order, colour-array overrides and non-integral atlas slices.
// The Windows probe separately exercises the actual upstream CSkinParser.
function resolve(family, variant, style, dpi, options = {}) {
  let text = files[family.directory + "/" + (style === "win7" ? "Skin7.txt" : "Skin.txt")];
  if (variant !== 0) text += "\n[TRUE]\n" + files[family.directory + "/Colorway-" + family.colorways[variant].id + ".txt"];
  const declarations = [];
  for (const match of text.matchAll(/^OPTION(?:_(STRING|COLOR))?\s+([A-Z_]+)=([^\n]+)$/gm)) {
    const parts = match[3].match(/"(?:[^"]*)"|[^,]+|(?<=,)(?=,)/g).map(s => s.trim());
    declarations.push({type:match[1] || "BOOL", name:match[2], def:parts[1] === "1", condition:parts[2] || "", disabled:(parts[3] || "").replace(/^"|"$/g,"")});
  }
  const groupChoice = new Map();
  for (const d of declarations) if (d.name === "RADIOGROUP") {
    const names = d.condition.split("|"), members = declarations.filter(x => names.includes(x.name));
    const selected = members.filter(x => Object.hasOwn(options,x.name) ? options[x.name] === "1" : x.def);
    const winner = selected.length === 1 ? selected[0] : members.find(x => x.def) || members[0];
    for (const member of members) groupChoice.set(member.name, member === winner);
  }
  const values = new Set(style === "classic2" ? ["TWO_COLUMNS"] : []);
  if (dpi >= 144) values.add("HIGH_DPI");
  const assetDpi = DPIS.filter(x => x <= dpi).at(-1);
  if (assetDpi > 96) values.add(assetDpi + "_DPI");
  const macros = {};
  for (const d of declarations) {
    if (d.name === "RADIOGROUP") continue;
    const enabled = groupChoice.has(d.name) || !d.condition || evaluate(d.condition, values);
    let active = false;
    if (d.type === "BOOL") active = groupChoice.has(d.name) ? groupChoice.get(d.name) : enabled ? (Object.hasOwn(options,d.name) ? options[d.name] === "1" : d.def) : d.disabled === "1";
    else active = enabled && Object.hasOwn(options,d.name);
    if (active) {
      values.add(d.name);
      if (d.type !== "BOOL") macros[d.name] = d.type === "COLOR" ? "#" + options[d.name].match(/../g).reverse().join("") : options[d.name];
    }
  }
  let enabled = true;
  const settings = {};
  for (const line of text.split("\n")) {
    if (line.startsWith("[")) { enabled = evaluate(line.slice(1,-1), values); continue; }
    if (!enabled || line.startsWith(";") || line.startsWith("OPTION")) continue;
    const match = /^([^=]+)=(.*)$/.exec(line);
    if (match) settings[match[1]] = match[2].replace(/@([A-Z_]+)@/g, (whole,key) => macros[key] ?? whole);
  }
  return {settings, values};
}
const sum = value => value.split(",").map(Number).reduce((a,b) => a+b,0);
function checkImage(map, settings, name, states = 1) {
  const id = settings[name + "_mask"], data = map.get(id);
  assert.ok(data, name + " missing mask " + id);
  const d = dimensions(data);
  assert.equal(sum(settings[name + "_slices_X"]), d.width, name + " X slices");
  assert.equal(sum(settings[name + "_slices_Y"]) * states, d.height, name + " Y slices");
}
test("the catalog has nine distinct base colourways with checked contrast and six native targets", () => {
  validateCatalog(catalog);
  assert.equal(catalog.families.reduce((n,f) => n+f.colorways.length,0),9);
  assert.equal(Object.keys(files).filter(x => x.endsWith(".vcxproj")).length,6);
  for (const f of catalog.families) for (const p of f.colorways) {
    assert.ok(contrast(p.text,p.surface)>=4.5);
    assert.ok(contrast(p.text,p.secondary)>=4.5);
    assert.ok(contrast(p.accentText,p.accent)>=4.5);
  }
});
test("malformed, duplicate, path-like and low contrast catalog values fail closed", () => {
  for (const mutate of [
    x => x.schemaVersion=99,
    x => delete x.families[0].id,
    x => delete x.families[0].colorways[0].id,
    x => delete x.families[0].colorways[0].name,
    x => x.families[1].directory=x.families[0].directory.toUpperCase(),
    x => x.families[1].name="Extreme WORKSHOP",
    x => x.families[0].directory="../Escape",
    x => x.families[0].fontPoints=5000,
    x => x.families[0].textureEnabled="true",
    x => x.families[0].colorways[0].accent="#12",
    x => x.families[0].colorways[0].text=x.families[0].colorways[0].surface,
    x => x.families[1].id=x.families[0].id,
    x => x.families[0].colorways[1].id=x.families[0].colorways[0].id,
    x => x.families[0].description="Injected\nMain_bitmap=999"
  ]) {
    const copy=structuredClone(catalog); mutate(copy); assert.throws(()=>validateCatalog(copy));
  }
});
test("BMP writer preserves bottom-up BGR order, alpha and row padding", () => {
  const data=bmp(1,2,(x,y)=>y===0?[0x11,0x22,0x33]:[0x44,0x55,0x66]);
  assert.deepEqual([...data.slice(54)],[0x66,0x55,0x44,0,0x33,0x22,0x11,0]);
  assert.equal(new DataView(data.buffer).getUint32(2,true),data.length);
  const rgba=bmp(1,1,()=>[1,2,3,4],true);
  assert.deepEqual([...rgba.slice(54)],[3,2,1,4]);
  assert.throws(()=>bmp(257,1,()=>[0,0,0]));
  assert.throws(()=>bmp(1,1,()=>[300,0,0]));
});
test("fractional DPI resource dimensions match native integer slices for every menu mode", () => {
  let checked=0;
  for (const f of catalog.families) {
    const map=resources(f);
    for (let variant=0;variant<f.colorways.length;variant++) for (const style of ["classic1","classic2","win7"]) for (const dpi of DPIS) for (const heavy of ["0","1"]) for (const gradients of ["0","1"]) {
      const {settings:s}=resolve(f,variant,style,dpi,{HEAVY_BORDER:heavy,GRADIENTS:gradients});
      assert.equal(s.Main_background,f.colorways[variant].surface);
      checkImage(map,s,"Main_bitmap"); checkImage(map,s,"Submenu_bitmap");
      checkImage(map,s,"Main_pager",2); checkImage(map,s,"Submenu_pager",2);
      checkImage(map,s,"Scrollbar_thumb",3); checkImage(map,s,"Scrollbar_button",3);
      assert.deepEqual(dimensions(map.get(s.Main_bitmap_mask)),dimensions(map.get(s.Main_pattern_mask)));
      assert.deepEqual(dimensions(map.get(s.Main_arrow_mask)),{width:Math.floor((6*dpi+48)/96),height:2*Math.floor((8*dpi+48)/96),bpp:32});
      assert.equal(s.Main_arrow_mask,s.Submenu_arrow_mask);
      if (style==="win7") {
        checkImage(map,s,"Main_bitmap_search"); checkImage(map,s,"Main_bitmap_jump");
        assert.deepEqual(dimensions(map.get(s.Main_bitmap_search_mask)),dimensions(map.get(s.Main_pattern_search_mask)));
      }
      for (const prefix of ["Main","Main2","Submenu","List","Programs"]) {
        if(s[prefix+"_selection_mask"]!=="0") checkImage(map,s,prefix+"_selection");
        checkImage(map,s,prefix+"_split_selection",3);
      }
      assert.ok(!Object.values(s).some(x=>/@[A-Z_]+@/.test(x)),"unexpanded macro");
      checked++;
    }
  }
  assert.equal(checked,756);
});
test("split masks cover every native state and honour flat and system-colour modes", () => {
  let checked=0;
  for(const f of catalog.families) {
    const map=resources(f);
    for(const style of ["classic1","classic2","win7","allprograms"]) for(const dpi of DPIS) {
      for(const mode of ["flat","gradient","system"]) {
        const options={GRADIENTS:mode==="flat"?"0":"1",...(mode==="system"?{SYSTEM_COLORS:"1",TEXTURE:"1"}:{})};
        const {settings:s}=resolve(f,0,style,dpi,options);
        for(const [prefix,shutdown] of [
          ...["Main","Main2","Submenu","List","Programs"].map(x=>[x+"_split_selection",false]),
          ...["Shutdown","Shutdown_search","Shutdown_jump"].map(x=>[x+"_selection",true])
        ]) {
          checkImage(map,s,prefix,3);
          const data=map.get(s[prefix+"_mask"]), d=dimensions(data), cell=sum(s[prefix+"_slices_Y"]);
          assert.equal(d.bpp,32,prefix+" alpha channel");
          assert.equal(d.width,2*cell,prefix+" two independently rendered halves");
          for(let state=0;state<3;state++) {
            const transparent=state===0 && !shutdown;
            for(let y=0;y<cell;y++) for(let x=0;x<d.width;x++) {
              const p=pixelAt(data,x,state*cell+y);
              assert.equal(p[3],transparent?0:255,prefix+" state "+state+" alpha");
              if(transparent) assert.deepEqual(p,[0,0,0,0]);
              if(mode!=="gradient") assert.deepEqual(p,pixelAt(data,x,state*cell),prefix+" flat state "+state);
            }
            if(mode==="gradient" && !transparent) {
              for(const x of [Math.floor(cell/2),cell+Math.floor(cell/2)])
                assert.notDeepEqual(pixelAt(data,x,state*cell),pixelAt(data,x,(state+1)*cell-1),prefix+" gradient state "+state);
            }
          }
        }
        checked++;
      }
    }
  }
  assert.equal(checked,252);
});
test("authored split foregrounds retain contrast across normal, hot and pressed fills", () => {
  for(const f of catalog.families) for(const p of f.colorways) for(const dpi of DPIS) {
    const base=rgb(p.accent), border=rgb(p.border);
    for(const kind of ["split_flat","split_gradient","shutdown_flat","shutdown_gradient"]) {
      const data=files[f.directory+"/assets/"+kind+"-"+dpi+".bmp"], d=dimensions(data);
      // Text is painted in the body of the half, away from its divider.
      for(let y=0;y<d.height;y++) {
        const [tint,,,alpha]=pixelAt(data,Math.floor(d.width/4),y);
        if(!alpha) continue;
        const fill="#"+base.map((c,i)=>Math.floor((c*(255-tint)+border[i]*tint)/255).toString(16).padStart(2,"0")).join("");
        assert.ok(contrast(p.accentText,fill)>=4.5,f.id+"/"+p.id+" "+kind+" row "+y);
      }
    }
  }
});
test("two color overrides compose and use native COLORREF byte order", () => {
  assert.equal(colorref("#123456"),"563412");
  for(const f of catalog.families) for(let v=0;v<3;v++) {
    const {settings:s}=resolve(f,v,"win7",120,{COLOR_TEXT:"563412",COLOR_ACCENTTEXT:"EFCDAB",COLOR_ACCENT:"483726"});
    assert.equal(s.Main_text_color_tint1,"#123456");
    assert.equal(s.Main_text_color_tint2,"#ABCDEF");
    assert.equal(s.Main2_text_color_tint1,"#123456");
    assert.equal(s.Main2_text_color_tint2,"#ABCDEF");
    assert.equal(s.Main_selection,"#263748");
    assert.equal(s.Main_bitmap_tint3,"#263748");
    assert.equal(s.Search_text_color_tint1,"#123456");
    assert.equal(s.Main_background,f.colorways[v].surface);
  }
});
test("system colour fallback wins over persisted custom colours, textures and gradients", () => {
  for(const f of catalog.families) for(let v=0;v<3;v++) {
    const {settings:s,values}=resolve(f,v,"win7",144,{SYSTEM_COLORS:"1",TEXTURE:"1",GRADIENTS:"1",COLOR_TEXT:"000000",COLOR_SURFACE:"FFFFFF"});
    assert.equal(s.Main_background,"$SystemMenu");
    assert.equal(s.Main_text_color,"$SystemMenuText,$SystemHighlightText,$SystemGrayText,$SystemHighlightText");
    assert.equal(s.Main_text_color_mask,"0");
    assert.equal(s.Search_text_background,"$SystemWindow");
    assert.equal(s.Pattern1,"0");
    assert.ok(!values.has("GRADIENTS")); assert.ok(!values.has("TEXTURE")); assert.ok(!values.has("COLOR_TEXT"));
    assert.equal(s.Scrollbar_button_mask,"0");
  }
});
test("native font and density controls remain independent at all authored sizes", () => {
  for(const f of catalog.families) for(const [option,points] of [["TYPE_SMALL",9],["TYPE_MEDIUM",10],["TYPE_LARGE",12]]) {
    const opts={TYPE_SMALL:"0",TYPE_MEDIUM:"0",TYPE_LARGE:"0",[option]:"1",FONT_FACE:"Consolas",DENSITY_COMPACT:"0",DENSITY_COMFORTABLE:"0",DENSITY_TOUCH:"1"};
    const {settings:s}=resolve(f,0,"classic2",192,opts);
    assert.equal(s.Main_font,'"Consolas",normal,-'+points+",100%");
    assert.equal(s.Submenu_font,s.Main_font);
    assert.equal(s.Main_text_padding,"3,8,7,8,100%");
    assert.equal(s.Main_icon_padding,"4,8,4,8,100%");
  }
});
test("fixed native search atlas and low-amplitude texture preserve their contracts", () => {
  for(const f of catalog.families) {
    assert.deepEqual(dimensions(files[f.directory+"/assets/search-atlas.bmp"]),{width:80,height:36,bpp:32});
    for(const dpi of DPIS) {
      const data=files[f.directory+"/assets/texture-"+dpi+".bmp"];
      assert.equal(dimensions(data).bpp,32);
      for(let offset=57;offset<data.length;offset+=4) assert.ok(data[offset]<=12);
    }
  }
});
test("resource generation is deterministic and project identities do not collide", () => {
  const second=buildFiles(catalog), guids=new Set();
  assert.deepEqual(Object.keys(files),Object.keys(second));
  for(const name of Object.keys(files)) {
    assert.deepEqual(files[name],second[name]);
    if(name.endsWith(".vcxproj")) {
      const guid=/<ProjectGuid>([^<]+)<\/ProjectGuid>/.exec(files[name])[1];
      assert.ok(!guids.has(guid)); guids.add(guid);
      assert.match(files[name],/<Import Project="\.\.\\\.\.\\\.\.\\Skin.props"/);
      assert.match(files[name],/<TargetExt>\.skin7?<\/TargetExt>/);
    }
  }
});

