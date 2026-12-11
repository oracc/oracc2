<?xml version='1.0'?>

<xsl:stylesheet version="1.0" 
  xmlns="http://oracc.org/ns/cbd/2.0"
  xmlns:cbd="http://oracc.org/ns/cbd/2.0"
  xmlns:xh="http://www.w3.org/1999/xhtml"
  xmlns:dc="http://dublincore.org/documents/2003/06/02/dces/"
  xmlns:xsl="http://www.w3.org/1999/XSL/Transform"
  xmlns:ex="http://exslt.org/common"
  extension-element-prefixes="ex"
  >

<xsl:output method="text" encoding="utf-8"/>

<xsl:variable name="letters" select="*/cbd:letter"/>

<xsl:template match="/">
  <xsl:call-template name="letters-tsv"/>
  <xsl:call-template name="letters-lists"/>
</xsl:template>

<xsl:template name="letters-tsv">
  <xsl:for-each select="$letters">
    <xsl:value-of select="@dc:title"/>
    <xsl:text>&#x9;</xsl:text>
    <xsl:value-of select="concat('L',format-number(count(preceding-sibling::*)+1,'000'))"/>
    <xsl:text>&#xa;</xsl:text>
  </xsl:for-each>
</xsl:template>

<xsl:template name="letters-lists">
  <xsl:for-each select="$letters">
    <xsl:variable name="list-file">
      <xsl:value-of select="concat('01bld/',/*/@n,'/L',format-number(count(preceding-sibling::*)+1,'000'),'.lst')"/>
    </xsl:variable>
    <ex:document href="{$list-file}" method="text" encoding="utf-8">
      <!--<xsl:message><xsl:value-of select="$list-file"/></xsl:message>-->
      <xsl:for-each select="cbd:entry">
	<xsl:value-of select="@xml:id"/>
	<xsl:text>&#xa;</xsl:text>	
      </xsl:for-each>
    </ex:document>
  </xsl:for-each>  
</xsl:template>

</xsl:stylesheet>
