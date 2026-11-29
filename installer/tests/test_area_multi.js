// Multi-area queue in the web UI; no browser or robot commands.
const fs=require('node:fs'),vm=require('node:vm'),assert=require('node:assert/strict'),path=require('node:path');
const text=fs.readFileSync(path.join(__dirname,'../../src/web/app.js'),'utf8');
const ctx=vm.createContext({});
vm.runInContext('var app={};var redraws=0;function renderSelection(){}function drawMap(){redraws++;}'+text.slice(text.indexOf('function areaLimit('),text.indexOf('function renderAreaList(')),ctx);
const run=code=>vm.runInContext(code,ctx);
run("app={tool:'area',areaQueue:[],selection:{x:1,y:2,width:5,height:6},status:{capabilities:{area_clean_max:10}}}");
assert.equal(run('areaLimit()'),10);
run('addArea()');assert.equal(run('app.areaQueue.length'),1);assert.equal(run('app.selection'),null);
assert.deepEqual(JSON.parse(run('JSON.stringify(areaRects())')),[{x:1,y:2,width:5,height:6}]);
run("app.selection={x:10,y:10,width:3,height:3}");assert.equal(run('areaRects().length'),2);
// Too small rectangles are not queued.
run("app.selection={x:0,y:0,width:1,height:4};addArea()");assert.equal(run('app.areaQueue.length'),1);
// The tenth rectangle stays as the live selection; the queue never exceeds limit-1.
run("app.areaQueue=Array.from({length:9},(_,i)=>({x:i,y:i,width:2,height:2}));app.selection={x:50,y:50,width:4,height:4};addArea()");
assert.equal(run('app.areaQueue.length'),9);assert.equal(run('areaRects().length'),10);
// Old agents (no area_clean_max) and unverified app servers keep one rectangle.
run("app.status={capabilities:{}}");assert.equal(run('areaLimit()'),1);
run("app.status={capabilities:{area_clean_max:1}};app.areaQueue=[];app.selection={x:1,y:1,width:3,height:3};addArea()");assert.equal(run('app.areaQueue.length'),0);
run("app.status={capabilities:{area_clean_max:99}}");assert.equal(run('areaLimit()'),10);
// Other tools never contribute the live selection.
run("app.tool='zone';app.areaQueue=[]");assert.equal(run('areaRects().length'),0);
console.log('Multi-area queue limits, legacy single-area fallback and tool isolation: PASS');
