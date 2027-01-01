# Factor repeated straight-line cc65 instructions into leaf subroutines.
# Only the 6502 return stack changes. Exclude branches, hardware stack
# operations, local labels and inline data. Never outline a helper twice.
if (-not ('BasicOutline' -as [type])) {
Add-Type -TypeDefinition @"
using System;
using System.Collections.Generic;
using System.Text.RegularExpressions;
using System.IO;
public static class BasicOutline {
    class Block {
        public List<int> sites = new List<int>();
        public int count, gain;
    }
    public static void Run(string file) {
        var src=File.ReadAllLines(file);
        var cost=new int[src.Length];
        var prefix=new string[src.Length];
        var ops=new Regex(@"^(?:(L[0-9A-F]+:)\s*|\s+)(lda|ldx|ldy|sta|stx|sty|adc|sbc|and|ora|eor|cmp|cpx|cpy|tax|tay|txa|tya|inc|dec|iny|inx|dey|dex|asl|lsr|rol|ror|sec|clc|jsr)\s*([^;]*)$");
        var unsafeArg=new Regex(@"L[0-9A-F]{4}|@|:|callax|pushret|enter|leave");
        var blocks=new Dictionary<string,Block>();
        var candidates=new List<Block>();
        for(int i=0;i<src.Length;i++) {
            var m=ops.Match(src[i]);
            if(!m.Success) continue;
            string arg=m.Groups[3].Value.Trim(), op=m.Groups[2].Value;
            if(unsafeArg.IsMatch(arg)) continue;
            prefix[i]=m.Groups[1].Value;
            src[i]="\t"+op+" "+arg;
            cost[i]=arg=="" || arg=="a" ? 1 : op=="jsr" || arg.StartsWith("_") ? 3 : 2;
        }
        for(int i=0;i<src.Length;i++) {
            string key="";
            int bytes=0;
            for(int j=i;j<src.Length && j<i+22 && cost[j]>0;j++) {
                if(j>i && prefix[j]!="") break;
                key+=src[j]+"\n";
                bytes+=cost[j];
                if(bytes<5) continue;
                Block b;
                if(!blocks.TryGetValue(key,out b)) {
                    b=new Block(); b.count=j-i+1; blocks.Add(key,b); candidates.Add(b);
                }
                b.sites.Add(i);
                b.gain=(bytes-3)*b.sites.Count-bytes-1;
            }
        }
        candidates.Sort((a,b)=> b.gain!=a.gain ? b.gain.CompareTo(a.gain) : a.sites[0].CompareTo(b.sites[0]));
        var helpers=new List<string>();
        helpers.Add(".segment \"CODE\"");
        foreach(var b in candidates) {
            if(b.gain<=0) break;
            int end=0, bytes=0;
            var sites=new List<int>();
            foreach(int i in b.sites) {
                if(i<end) continue;
                bytes=0;
                for(int j=i;j<i+b.count;j++) {
                    if(cost[j]==0) {bytes=0;break;}
                    bytes+=cost[j];
                }
                if(bytes>0) {sites.Add(i);end=i+b.count;}
            }
            if(sites.Count<2) continue;
            bytes=0;
            string label="vm_outline_"+helpers.Count;
            var body=new List<string>();
            for(int j=sites[0];j<sites[0]+b.count;j++) {body.Add(src[j]);bytes+=cost[j];}
            if((bytes-3)*sites.Count<=bytes+1) continue;
            helpers.Add(label+":");
            helpers.AddRange(body);
            helpers.Add("\trts");
            foreach(int i in sites) {
                for(int j=i;j<i+b.count;j++) {src[j]="";cost[j]=0;}
                src[i]="\tjsr "+label;
            }
        }
        for(int i=0;i<src.Length;i++) src[i]=prefix[i]+src[i];
        File.WriteAllLines(file,src);
        File.AppendAllLines(file,helpers);
    }
}
"@
}
function Build-BasicModule($Machine, $Suffix, $Module = 'basic-vm') {
    $asm=Join-Path $buildDir "$Module-$Suffix.s"
    $flags=@()
    if ($Suffix -eq 'c128') { $flags+='-DBASIC_NATIVE' }
    & (Join-Path $Cc65Bin 'cc65.exe') -t $Machine -O @flags -o $asm (Join-Path $projectRoot "src/apps/$Module.c")
    if ($LASTEXITCODE) {throw "$Module compilation failed for $Suffix"}
    [BasicOutline]::Run($asm)
    return $asm
}
