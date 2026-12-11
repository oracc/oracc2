<?xml version='1.0'?>

<xsl:stylesheet version="1.0" 
  xmlns="http://oracc.org/ns/cbd/2.0"
  xmlns:cbd="http://oracc.org/ns/cbd/2.0"
  xmlns:xsl="http://www.w3.org/1999/XSL/Transform">

<xsl:output method="xml" indent="no" encoding="utf-8"/>

<xsl:template match="cbd:entries">
  <summaries>
    <xsl:copy-of select="@*"/>
    <xsl:apply-templates/>
  </summaries> 
</xsl:template>

<xsl:template match="cbd:letter">
  <xsl:copy>
    <xsl:copy-of select="@*"/>
    <xsl:apply-templates/>
  </xsl:copy>
</xsl:template>

<xsl:template match="cbd:entry">
  <summary>
    <xsl:attribute name="ref"><xsl:value-of select="@xml:id"/></xsl:attribute>
    <xsl:for-each select="@*">
      <xsl:if test="not(local-name(.)='id')">
	<xsl:copy-of select="."/>
      </xsl:if>
    </xsl:for-each>
    <xsl:attribute name="periods">
      <xsl:for-each select="cbd:periods/cbd:p">
	<xsl:value-of select="."/>
	<xsl:if test="not(position()=last())">
	  <xsl:text>, </xsl:text>
	</xsl:if>
      </xsl:for-each>
    </xsl:attribute>
    <xsl:apply-templates 
	select="cbd:cf|cbd:gw|cbd:pos|cbd:root|cbd:dt|./*/cbd:base|./cbd:senses/cbd:sense/cbd:mng|./*/*/cbd:term"/>
  </summary>
</xsl:template>

<xsl:template match="*">
  <xsl:copy>
    <xsl:copy-of select="@*"/>
    <xsl:apply-templates/>
  </xsl:copy>
</xsl:template>

</xsl:stylesheet>
