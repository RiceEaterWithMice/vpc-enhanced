//========= Copyright 1996-2006, Valve Corporation, All rights reserved. ============//
//
// Purpose: VPC
//
//=====================================================================================//

#include "vpc.h"

#include "tier0/memdbgon.h"

void CVPC::SetMacro( const char *pName, const char *pValue, bool bSetupDefineInProjectFile )
{
	// Setup the macro.
	VPCStatus( false, "Set Macro: $%s = %s", pName, pValue );

	macro_t *pMacro = FindOrCreateMacro( pName, true, pValue );
	pMacro->m_bSetupDefineInProjectFile = bSetupDefineInProjectFile;
	pMacro->m_bInternalCreatedMacro = true;
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
macro_t *CVPC::FindOrCreateMacro( const char *pName, bool bCreate, const char *pValue )
{
	for ( int i = 0; i < m_Macros.Count(); i++ )
	{
		if ( !V_stricmp( pName, m_Macros[i].name.String() ) )
		{
			if ( pValue && V_stricmp( pValue, m_Macros[i].value.String() ) )
			{
				// update
				m_Macros[i].value = pValue;
			}

			return &m_Macros[i];
		}
	}

	if ( !bCreate )
	{
		return NULL;
	}

	int index = m_Macros.AddToTail();
	m_Macros[index].name  = pName;
	m_Macros[index].value = pValue;

	return &m_Macros[index];
}

int CVPC::GetMacrosMarkedForCompilerDefines( CUtlVector< macro_t* > &macroDefines )
{
	macroDefines.Purge();

	for ( int i = 0; i < m_Macros.Count(); i++ )
	{
		if ( m_Macros[i].m_bSetupDefineInProjectFile )
		{
			macroDefines.AddToTail( &m_Macros[i] );
		}
	}

	return macroDefines.Count();
}

static int __cdecl SortMacrosByNameLength( const macro_t *lhs, const macro_t *rhs )
{
	if ( lhs->name.Length() < rhs->name.Length() )
		return 1;
	if ( lhs->name.Length() > rhs->name.Length() )
		return -1;
	return 0;
}

void CVPC::ResolveMacrosInStringInternal( char const *pString, char *pOutBuff, int outBuffSize, bool bStringIsConditional )
{
	char	macroName[MAX_SYSTOKENCHARS];
	char	buffer1[MAX_SYSTOKENCHARS];
	char	buffer2[MAX_SYSTOKENCHARS];

	if ( !pOutBuff || outBuffSize <= 0 )
		return;

	pOutBuff[0] = '\0';
	if ( !pString )
	{
		g_pVPC->VPCError( "Cannot resolve macros in a null string." );
		return;
	}

	const size_t inputLength = strlen( pString );
	if ( inputLength >= sizeof( buffer1 ) )
	{
		g_pVPC->VPCError( "Macro input exceeds the %d-character token limit.", static_cast<int>( sizeof( buffer1 ) - 1 ) );
		return;
	}

	memcpy( buffer1, pString, inputLength + 1 );
	int i;

	// ensure a "greedy" match by sorting longest to shortest
	m_Macros.Sort( SortMacrosByNameLength );

	// iterate and resolve user macros until all macros resolved
	bool bDone;
	do
	{
		bDone = true;
		for ( i=0; i<m_Macros.Count(); i++ )
		{
			bool bDoReplace = true;
			const char *pMacroToken = m_Macros[i].name.String();
			const size_t macroTokenLength = strlen( pMacroToken );
			if ( macroTokenLength >= sizeof( macroName ) - 1 )
			{
				g_pVPC->VPCError( "Macro name exceeds the %d-character token limit.", static_cast<int>( sizeof( macroName ) - 2 ) );
				return;
			}

			macroName[0] = '$';
			memcpy( macroName + 1, pMacroToken, macroTokenLength + 1 );
			const char *pFound = V_stristr( buffer1, macroName );
			if ( pFound && bStringIsConditional )
			{
				// if expanding a conditional, give conditionals priority over macros
				// i.e. if the string we've found begins both a macro and conditional,
				// don't expand the macro
				for ( int j = 0; j < m_Conditionals.Count(); j++ )
				{
					if ( V_stristr( pFound+1, m_Conditionals[j].name.String() ) == pFound+1 )
					{
						bDoReplace = false;
						// the warning is super chatty about $LINUX and $POSIX
						if ( V_stricmp( macroName, "$LINUX" ) && V_stricmp( macroName, "$POSIX" ) )
							g_pVPC->VPCWarning( "Not replacing macro %s with its value (%s) in conditional %s\n", macroName, m_Macros[i].value.Length() ? m_Macros[i].value.String() : "null" , pFound );
						break;
					}
				}
			}

			// can't use ispunct as '|' and '&' are punctuation, but we dont want to warn on them
			if ( pFound && bStringIsConditional && bDoReplace &&
				( isalnum( pFound[strlen(macroName)] ) || pFound[strlen(macroName)] == '_' ) )
				g_pVPC->VPCWarning( "Replacing macro %s with its value (%s) in conditional %s\n", macroName, m_Macros[i].value.Length() ? m_Macros[i].value.String() : "null" , pFound );

			if ( !bDoReplace )
				continue;

			bool bReplacementBufferTooSmall = false;
			const bool bReplaced = Sys_ReplaceString(
				buffer1, macroName, m_Macros[i].value.String(), buffer2,
				sizeof( buffer2 ), &bReplacementBufferTooSmall );
			if ( bReplacementBufferTooSmall )
			{
				g_pVPC->VPCError( "Expansion of macro %s exceeds the %d-character token limit.",
					macroName, static_cast<int>( sizeof( buffer2 ) - 1 ) );
				return;
			}

			if ( bReplaced )
				bDone = false;

			const size_t replacementLength = strlen( buffer2 );
			memcpy( buffer1, buffer2, replacementLength + 1 );
		}
	}
	while ( !bDone );

	const size_t outputLength = strlen( buffer1 );
	const size_t outputCapacity = static_cast<size_t>( outBuffSize - 1 );
	const size_t copyLength = MIN( outputLength, outputCapacity );
	if ( outputLength > outputCapacity )
	{
		g_pVPC->VPCError( "Resolved macro string exceeds the %d-character output buffer limit.",
			static_cast<int>( outputCapacity ) );
	}

	memcpy( pOutBuff, buffer1, copyLength );
	pOutBuff[copyLength] = '\0';
}

void CVPC::ResolveMacrosInString( char const *pString, char *pOutBuff, int outBuffSize )
{
	ResolveMacrosInStringInternal( pString, pOutBuff, outBuffSize, false );
}

void CVPC::ResolveMacrosInConditional( char const *pString, char *pOutBuff, int outBuffSize )
{
	ResolveMacrosInStringInternal( pString, pOutBuff, outBuffSize, true );
}

void CVPC::RemoveScriptCreatedMacros()
{
	for ( int i=0; i < m_Macros.Count(); i++ )
	{
		if ( !m_Macros[i].m_bInternalCreatedMacro )
		{
			m_Macros.Remove( i );
			--i;
		}
	}
}

const char *CVPC::GetMacroValue( const char *pName )
{
	for ( int i = 0; i < m_Macros.Count(); i++ )
	{
		if ( !V_stricmp( pName, m_Macros[i].name.String() ) )
		{
			return m_Macros[i].value.String();
		}
	}

	// not found
	return "";
}
