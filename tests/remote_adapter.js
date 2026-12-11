// Reproduce a single controller in port four. No access to physical hardware.
window.report = new Uint8Array(37);
report[0] = 0x21;
report.set([0x14,0,0,128,127,130,129,25,27],28);
const device = {
  configuration:{interfaces:[{interfaceNumber:0,alternate:{endpoints:[
    {direction:"in",type:"interrupt",endpointNumber:1},
    {direction:"out",type:"interrupt",endpointNumber:2}
  ]}}]},
  async open(){ this.opened = true; },
  async claimInterface(n){ if (n !== 0) throw Error("Incorrect interface"); },
  async transferOut(n, data){
    if (n !== 2 || data[0] !== 0x13) throw Error("Wrong start command");
    return {status:"ok"};
  },
  async transferIn(n, size) {
    if (n !== 1 || size !== 37) throw Error("Wrong adapter read");
    await new Promise(resolve=>setTimeout(resolve,5));
    return {status:"ok",data:new DataView(report.buffer)};
  },
  async close(){ this.opened = false; }
};
Object.defineProperty(navigator,"usb",{value:{
  async requestDevice({filters:[filter]}) {
    if (filter.vendorId !== 0x057e || filter.productId !== 0x0337) throw Error("Wrong adapter");
    return device;
  }
}});
