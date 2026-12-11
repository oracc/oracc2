<?xml version='1.0'?>

<xsl:stylesheet version="1.0" 
  xmlns="http://www.w3.org/1999/xhtml"
  xmlns:xh="http://www.w3.org/1999/xhtml"
  xmlns:ex="http://exslt.org/common"
  xmlns:xsl="http://www.w3.org/1999/XSL/Transform"
  exclude-result-prefixes="xh"
  extension-element-prefixes="ex"
>

<xsl:import href="p4-html-standard.xsl"/>

<xsl:param name="oracc"/>
<xsl:param name="project" select="/*/@project"/>
<xsl:param name="subdir"/>

<xsl:variable name="subdir-str">
  <xsl:choose>
    <xsl:when test="string-length($subdir) > 0">
      <xsl:value-of select="concat($subdir,'/')"/>
    </xsl:when>
    <xsl:otherwise/>
  </xsl:choose>
</xsl:variable>

<xsl:template match="/">
  <xsl:apply-templates/>
</xsl:template>

<xsl:template match="xh:head"/>

<xsl:template match="xh:body">
  <xsl:apply-templates select="*/xh:div[@class='body']"/>
</xsl:template>

<xsl:template match="xh:div[@class='body']">
  <xsl:variable name="outfile" select="concat($oracc,'/',$project,'/01bld/www/cbd/',$subdir-str,@xml:id,'.html')"/>
  <!--<xsl:message>gsplit div[class=body] outfile=<xsl:value-of select="$outfile"/></xsl:message>-->
  <ex:document href="{$outfile}"
    method="xml" encoding="utf-8"
    indent="yes">
    <xsl:call-template name="make-html">
      <xsl:with-param name="project" select="$project"/>
      <xsl:with-param name="webtype" select="'cbd'"/>
      <xsl:with-param name="with-hr" select="false()"/>
      <xsl:with-param name="with-trailer" select="false()"/>
      <xsl:with-param name="body-class" select="ancestor::xh:body/@class"/>
    </xsl:call-template>
  </ex:document>
</xsl:template>

<!-- 2024-11-15 modify call-back to use new div#p4Article -->
<xsl:template name="call-back">
  <xsl:copy>
    <xsl:copy-of select="@class|@id|@name|@data-cf|@data-gw|@data-pos"/>
    <xsl:copy-of select="*"/>
  </xsl:copy>
</xsl:template>

<xsl:template match="text()"/>

</xsl:stylesheet>
