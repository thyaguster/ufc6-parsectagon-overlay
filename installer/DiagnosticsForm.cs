// SPDX-License-Identifier: GPL-2.0-only
using System;
using System.ComponentModel;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.Windows.Forms;
namespace UFC6OverlaySetup {
 public sealed class DiagnosticsForm:ModernForm {
  readonly string folder,version,renderer;readonly int pid;
  readonly TextBox status=new TextBox();readonly ModernButton export=new ModernButton(),open=new ModernButton();
  readonly PillToggle debug=new PillToggle();string saved;bool busy,reverting;
  public DiagnosticsForm(string version,string folder,string renderer="unknown",int pid=0){
   this.version=version;this.folder=folder;this.renderer=renderer;this.pid=pid;
   Text="UFC 6 Parsectagon Overlay Support";ClientSize=new Size(680,560);
   var card=new ModernCard{Bounds=new Rectangle(28,164,624,172)};
   card.Controls.Add(ModernUi.Label("Create a support report",20,16,584,27,12,true));
   status.SetBounds(20,52,584,100);ModernUi.Status(status);
   status.Text="Collect the overlay's logs and component checks in one ZIP.\r\nPersonal paths are removed. Review the report before sharing.\r\nNo save files or game content are included; nothing is uploaded.";card.Controls.Add(status);
   var debugCard=new ModernCard{Bounds=new Rectangle(28,348,624,78)};
   debugCard.Controls.Add(ModernUi.Label("Debug log",20,12,480,24,11,true));
   debugCard.Controls.Add(ModernUi.Label("Turn on, start the game, close it, then export. Applies at the next game start.",20,40,500,26,9,false,true));
   debug.AccessibleName="Debug log";debug.Checked=OverlayConfig.DebugLog(folder);
   // The switch fills its background with the colour of its parent.
   var holder=new Panel{Bounds=new Rectangle(522,26,82,26),BackColor=ModernUi.Card};holder.Controls.Add(debug);debugCard.Controls.Add(holder);
   debug.CheckedChanged+=delegate{if(reverting)return;try{OverlayConfig.SetDebugLog(folder,debug.Checked);status.Text=debug.Checked?"Debug log is on. Start the game, repeat the problem, close the game, and export the report here.\r\nTurn it off again afterwards.":"Debug log is off.";}catch(Exception e){status.Text="Could not change the debug log: "+e.Message;reverting=true;debug.Checked=!debug.Checked;reverting=false;}};
   export.Text="Export support report";export.SetBounds(28,448,294,44);export.Tone=ButtonTone.Primary;
   open.Text="Show report in folder";open.SetBounds(338,448,314,44);open.Enabled=false;
   Controls.AddRange(new Control[]{ModernUi.Logo(28,66,64),ModernUi.Label("Overlay diagnostics",110,70,530,40,22,true),ModernUi.Label("Support tools  v"+version,112,116,530,24,10,false,true),card,debugCard,export,open,ModernUi.Label("Reports: Documents / UFC 6 Parsectagon Overlay / SupportReports",28,514,624,24,9,false,true)});
   export.Click+=delegate{Export();};open.Click+=delegate{if(saved!=null&&File.Exists(saved))Process.Start(new ProcessStartInfo("explorer.exe","/select,\""+saved+"\""){UseShellExecute=true});};
   FormClosing+=delegate(object sender,FormClosingEventArgs e){if(busy)e.Cancel=true;};
  }
  void Export(){
   busy=true;export.Enabled=open.Enabled=false;status.Text="Collecting and verifying the report...";
   var worker=new BackgroundWorker();
   worker.DoWork+=delegate(object sender,DoWorkEventArgs e){string documents=Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments);if(string.IsNullOrEmpty(documents))throw new IOException("Windows Documents folder is unavailable.");e.Result=Diagnostics.Export(folder,Path.Combine(documents,"UFC 6 Parsectagon Overlay","SupportReports"),version,renderer,pid);};
   worker.RunWorkerCompleted+=delegate(object sender,RunWorkerCompletedEventArgs e){busy=false;export.Enabled=true;if(e.Error!=null)status.Text="Could not create the report: "+e.Error.Message;else{saved=(string)e.Result;open.Enabled=true;status.Text="Support report saved and verified.\r\n"+saved+"\r\nReview the ZIP, then share it with your support request.";}worker.Dispose();};worker.RunWorkerAsync();
  }
 }
}
