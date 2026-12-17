<?xml version="1.0" encoding="UTF-8"?>
<SCL xmlns="http://www.iec.ch/61850/2003/SCL" version="2007" revision="B">
 <Header id="SYNTHETIC_DEMO" version="1" revision="0"/>
 <Communication>
  <SubNetwork name="DEMO_NET" type="8-MMS"><ConnectedAP iedName="DEMO_IED" apName="S1"><Address><P type="IP">192.0.2.20</P><P type="IP-SUBNET">255.255.255.0</P></Address></ConnectedAP></SubNetwork>
 </Communication>
 <IED name="DEMO_IED" desc="Synthetic demo IED" manufacturer="DEMO">
  <AccessPoint name="S1"><Server><LDevice inst="LD0" desc="Bay controller">
   <LN0 lnClass="LLN0" inst="" lnType="DemoLLN0">
    <DataSet name="DemoStatus" desc="Bay status"><FCDA ldInst="LD0" lnClass="GGIO" lnInst="1" doName="Ind1" daName="stVal" fc="ST"/><FCDA ldInst="LD0" lnClass="GGIO" lnInst="1" doName="Ind2" daName="stVal" fc="ST"/></DataSet>
    <ReportControl name="DemoReport" rptID="DEMO_STATUS" datSet="DemoStatus" confRev="1" buffered="false" desc="Bay status report"><TrgOps dchg="true" qchg="true"/><OptFields seqNum="true" timeStamp="true" reasonCode="true" dataSet="true"/><RptEnabled max="2"/></ReportControl>
   </LN0>
   <LN lnClass="GGIO" inst="1" lnType="DemoGGIO" desc="Digital indications">
    <DOI name="Ind1" desc="Breaker position"><DAI name="stVal"><Val>true</Val></DAI></DOI>
    <DOI name="Ind2" desc="Local mode"><DAI name="stVal"><Val>false</Val></DAI></DOI>
    <DOI name="Ind3" desc="Protection alarm"><DAI name="stVal"><Val>false</Val></DAI></DOI>
    <DOI name="Ind4" desc="Link healthy"><DAI name="stVal"><Val>true</Val></DAI></DOI>
   </LN>
   <LN lnClass="MMXU" inst="1" lnType="DemoMMXU" desc="Measurements"><DOI name="Hz" desc="Bus frequency"><SDI name="mag"><DAI name="f"><Val>50.0</Val></DAI></SDI></DOI></LN>
  </LDevice></Server></AccessPoint>
 </IED>
 <DataTypeTemplates>
  <LNodeType id="DemoLLN0" lnClass="LLN0"/>
  <LNodeType id="DemoGGIO" lnClass="GGIO"><DO name="Ind1" type="DemoSPS"/><DO name="Ind2" type="DemoSPS"/><DO name="Ind3" type="DemoSPS"/><DO name="Ind4" type="DemoSPS"/></LNodeType>
  <LNodeType id="DemoMMXU" lnClass="MMXU"><DO name="Hz" type="DemoMV"/></LNodeType>
  <DOType id="DemoSPS" cdc="SPS"><DA name="stVal" bType="BOOLEAN" fc="ST" dchg="true"/><DA name="q" bType="Quality" fc="ST" qchg="true"/><DA name="t" bType="Timestamp" fc="ST"/></DOType>
  <DOType id="DemoMV" cdc="MV"><DA name="mag" bType="Struct" type="DemoAnalogueValue" fc="MX" dchg="true"/><DA name="q" bType="Quality" fc="MX" qchg="true"/><DA name="t" bType="Timestamp" fc="MX"/></DOType>
  <DAType id="DemoAnalogueValue"><BDA name="f" bType="FLOAT32"/></DAType>
 </DataTypeTemplates>
</SCL>
